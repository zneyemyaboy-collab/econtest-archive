param(
    [string]$KeilRoot = "C:\keil5",
    [string]$Target = "G474"
)

$ErrorActionPreference = "Stop"

$RepoRoot = Resolve-Path (Join-Path $PSScriptRoot "..")
$Project = Join-Path $RepoRoot "MDK-ARM\G474.uvprojx"
$Uv4 = Join-Path $KeilRoot "UV4\UV4.exe"

foreach ($Path in @($Project, $Uv4)) {
    if (-not (Test-Path -LiteralPath $Path)) {
        throw "Required Keil path not found: $Path"
    }
}

Write-Host "Opening Keil debugger."
Write-Host "Project: $Project"
Write-Host "Target: $Target"

Start-Process `
    -FilePath $Uv4 `
    -ArgumentList @("-d", $Project, "-t", $Target) `
    -WorkingDirectory (Split-Path $Project -Parent)
