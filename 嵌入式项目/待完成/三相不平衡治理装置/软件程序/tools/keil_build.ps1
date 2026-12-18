param(
    [string]$KeilRoot = "C:\keil5",
    [string]$Target = "G474"
)

$ErrorActionPreference = "Stop"

$RepoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$Project = Join-Path $RepoRoot "MDK-ARM\G474.uvprojx"
$Uv4 = Join-Path $KeilRoot "UV4\UV4.exe"
$Armcc = Join-Path $KeilRoot "ARM\ARMCC\bin\armcc.exe"
$BuildLog = Join-Path $RepoRoot "MDK-ARM\$Target\$Target.build_log.htm"

foreach ($Path in @($Project, $Uv4, $Armcc)) {
    if (-not (Test-Path -LiteralPath $Path)) {
        throw "Required Keil path not found: $Path"
    }
}

Write-Host "Using Keil: $Uv4"
Write-Host "Using ARMCC: $Armcc"
Write-Host "Project: $Project"
Write-Host "Target: $Target"

$Process = Start-Process `
    -FilePath $Uv4 `
    -ArgumentList @("-b", $Project, "-t", $Target, "-j0") `
    -WorkingDirectory (Split-Path $Project -Parent) `
    -Wait `
    -PassThru `
    -WindowStyle Hidden

if (-not (Test-Path -LiteralPath $BuildLog)) {
    throw "UV4 build log was not found after exit code $($Process.ExitCode): $BuildLog"
}

$LogText = Get-Content -LiteralPath $BuildLog -Raw
if ($LogText -notmatch "0 Error\(s\)") {
    Write-Host $LogText
    throw "Keil build did not finish cleanly. UV4 exit code: $($Process.ExitCode). See: $BuildLog"
}

if ($Process.ExitCode -ne 0) {
    Write-Host "UV4 returned exit code $($Process.ExitCode), but the build log reports 0 errors. Treating this as a warning-only build."
}

Write-Host "Keil build passed."
Write-Host "Log: $BuildLog"
Write-Host "HEX: $(Join-Path $RepoRoot "MDK-ARM\$Target\$Target.hex")"
Write-Host "AXF: $(Join-Path $RepoRoot "MDK-ARM\$Target\$Target.axf")"
