param(
    [string]$KeilRoot = "C:\keil5",
    [string]$Target = "G474",
    [switch]$Rebuild
)

$ErrorActionPreference = "Stop"

$RepoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$Project = Join-Path $RepoRoot "MDK-ARM\G474.uvprojx"
$Uv4 = Join-Path $KeilRoot "UV4\UV4.exe"
$Armcc = Join-Path $KeilRoot "ARM\ARMCC\bin\armcc.exe"
$BuildLog = Join-Path $RepoRoot "MDK-ARM\$Target\$Target.build_log.htm"
$HexFile = Join-Path $RepoRoot "MDK-ARM\$Target\$Target.hex"
$AxfFile = Join-Path $RepoRoot "MDK-ARM\$Target\$Target.axf"

foreach ($Path in @($Project, $Uv4, $Armcc)) {
    if (-not (Test-Path -LiteralPath $Path)) {
        throw "Required Keil path not found: $Path"
    }
}

Write-Host "Using Keil: $Uv4"
Write-Host "Using ARMCC: $Armcc"
Write-Host "Project: $Project"
Write-Host "Target: $Target"

$BuildMode = if ($Rebuild) { "-r" } else { "-b" }
$QuotedProject = '"' + $Project + '"'
$BuildStartedUtc = [DateTime]::UtcNow

$Process = Start-Process `
    -FilePath $Uv4 `
    -ArgumentList @($BuildMode, $QuotedProject, "-t", $Target, "-j0") `
    -WorkingDirectory (Split-Path $Project -Parent) `
    -Wait `
    -PassThru `
    -WindowStyle Hidden

if (-not (Test-Path -LiteralPath $BuildLog)) {
    throw "UV4 build log was not found after exit code $($Process.ExitCode): $BuildLog"
}

$BuildLogInfo = Get-Item -LiteralPath $BuildLog
if ($BuildLogInfo.LastWriteTimeUtc -lt $BuildStartedUtc.AddSeconds(-2)) {
    throw "UV4 did not refresh the build log. Check project path quoting or an open Keil session: $BuildLog"
}

$LogText = Get-Content -LiteralPath $BuildLog -Raw
$SummaryMatches = [regex]::Matches(
    $LogText,
    '"[^"\r\n]+\.axf"\s+-\s+(\d+) Error\(s\),\s+(\d+) Warning\(s\)\.'
)
if ($SummaryMatches.Count -eq 0) {
    Write-Host $LogText
    throw "Keil build did not produce a final summary. UV4 exit code: $($Process.ExitCode). See: $BuildLog"
}

$FinalSummary = $SummaryMatches[$SummaryMatches.Count - 1]
$ErrorCount = [int]$FinalSummary.Groups[1].Value
$WarningCount = [int]$FinalSummary.Groups[2].Value
if ($ErrorCount -ne 0) {
    Write-Host $LogText
    throw "Keil build failed with $ErrorCount errors. UV4 exit code: $($Process.ExitCode). See: $BuildLog"
}

foreach ($Artifact in @($HexFile, $AxfFile)) {
    if (-not (Test-Path -LiteralPath $Artifact)) {
        throw "Keil build artifact is missing: $Artifact"
    }
    if ($Rebuild -and ((Get-Item -LiteralPath $Artifact).LastWriteTimeUtc -lt $BuildStartedUtc.AddSeconds(-2))) {
        throw "Keil rebuild did not refresh artifact: $Artifact"
    }
}

if ($Process.ExitCode -ne 0) {
    Write-Host "UV4 returned exit code $($Process.ExitCode), but the final summary reports 0 errors."
}

Write-Host "Keil build passed: 0 errors, $WarningCount warnings."
Write-Host "Log: $BuildLog"
Write-Host "HEX: $HexFile"
Write-Host "AXF: $AxfFile"
