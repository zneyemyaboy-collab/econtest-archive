param(
    [string]$Port,
    [int]$BaudRate = 115200,
    [int]$Seconds = 8
)

$ErrorActionPreference = "Stop"

$ports = [System.IO.Ports.SerialPort]::GetPortNames() | Sort-Object
if ([string]::IsNullOrWhiteSpace($Port)) {
    if ($ports.Count -eq 0) {
        throw "No serial ports were found. Connect the USB-TTL adapter first."
    }

    Write-Host "Available serial ports: $($ports -join ', ')"
    throw "Pass the target port, for example: -Port COM5"
}

$serial = [System.IO.Ports.SerialPort]::new(
    $Port,
    $BaudRate,
    [System.IO.Ports.Parity]::None,
    8,
    [System.IO.Ports.StopBits]::One
)
$serial.ReadTimeout = 1000
$serial.NewLine = "`n"

$valid = 0
$invalid = 0
$shown = 0
$deadline = [DateTime]::UtcNow.AddSeconds($Seconds)
$culture = [Globalization.CultureInfo]::InvariantCulture
$style = [Globalization.NumberStyles]::Float

try {
    $serial.Open()
    $serial.DiscardInBuffer()
    Write-Host "Listening on $Port at $BaudRate baud for $Seconds seconds..."

    while ([DateTime]::UtcNow -lt $deadline) {
        try {
            $line = $serial.ReadLine().Trim()
        }
        catch [TimeoutException] {
            continue
        }

        $parts = $line.Split(',')
        $frameOk = ($parts.Count -eq 4)
        if ($frameOk) {
            foreach ($part in $parts) {
                [double]$value = 0.0
                if (-not [double]::TryParse($part, $style, $culture, [ref]$value)) {
                    $frameOk = $false
                    break
                }
            }
        }

        if ($frameOk) {
            $valid++
            if ($shown -lt 10) {
                Write-Host $line
                $shown++
            }
        }
        else {
            $invalid++
        }
    }
}
finally {
    if ($serial.IsOpen) {
        $serial.Close()
    }
    $serial.Dispose()
}

Write-Host "Valid FireWater frames: $valid"
Write-Host "Invalid frames: $invalid"

if ($valid -eq 0) {
    throw "No valid four-channel FireWater frames were received."
}

Write-Host "UART and FireWater framing passed."
