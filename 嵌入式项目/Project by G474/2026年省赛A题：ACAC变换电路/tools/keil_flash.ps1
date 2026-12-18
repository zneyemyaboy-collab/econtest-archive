param(
    [string]$KeilRoot = "C:\keil5",
    [string]$Target = "G474",
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"

$RepoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$Project = Join-Path $RepoRoot "MDK-ARM\G474.uvprojx"
$Uv4 = Join-Path $KeilRoot "UV4\UV4.exe"
$Hex = Join-Path $RepoRoot "MDK-ARM\$Target\$Target.hex"

foreach ($Path in @($Project, $Uv4)) {
    if (-not (Test-Path -LiteralPath $Path)) {
        throw "Required Keil path not found: $Path"
    }
}

if (-not $SkipBuild) {
    & (Join-Path $PSScriptRoot "keil_build.ps1") -KeilRoot $KeilRoot -Target $Target
}

if (-not (Test-Path -LiteralPath $Hex)) {
    throw "HEX image not found: $Hex"
}

Write-Host "Flashing target with Keil UV4."
Write-Host "Project: $Project"
Write-Host "Target: $Target"
Write-Host "HEX: $Hex"

$Process = Start-Process `
    -FilePath $Uv4 `
    -ArgumentList @("-f", $Project, "-t", $Target, "-j0") `
    -WorkingDirectory (Split-Path $Project -Parent) `
    -Wait `
    -PassThru `
    -WindowStyle Hidden

if ($Process.ExitCode -ne 0) {
    throw "UV4 flash command failed with exit code $($Process.ExitCode)"
}

Write-Host "UV4 flash command finished. If the board did not program, check the selected debugger in MDK-ARM\G474.uvoptx and the physical probe connection."
