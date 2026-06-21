param(
    [string]$Configuration = "Release",
    [string]$Vst3Dir = "$env:CommonProgramFiles\VST3"
)

$ErrorActionPreference = "Stop"

$Root = Resolve-Path (Join-Path $PSScriptRoot "..")
$DelayPlugin = Join-Path $Root "delay\build-windows\NFPythonDelay_artefacts\$Configuration\VST3\NF Python Delay.vst3"
$TunePlugin = Join-Path $Root "AutoTune NF\build-windows\AuroraTuneNF_artefacts\$Configuration\VST3\AuroraTune NF.vst3"

if (-not (Test-Path $DelayPlugin)) {
    throw "Delay VST3 not found at $DelayPlugin. Run scripts/build_windows.ps1 first."
}

if (-not (Test-Path $TunePlugin)) {
    throw "AuroraTune VST3 not found at $TunePlugin. Run scripts/build_windows.ps1 first."
}

New-Item -ItemType Directory -Force -Path $Vst3Dir | Out-Null

function Install-Plugin {
    param(
        [string]$Source,
        [string]$Destination
    )

    if (Test-Path $Destination) {
        Remove-Item -Recurse -Force $Destination
    }

    Copy-Item -Recurse -Force $Source $Destination
    Write-Host "Installed $Destination"
}

Install-Plugin `
    -Source $DelayPlugin `
    -Destination (Join-Path $Vst3Dir "NF Python Delay.vst3")

Install-Plugin `
    -Source $TunePlugin `
    -Destination (Join-Path $Vst3Dir "AuroraTune NF.vst3")

Write-Host "Install complete. Rescan plugins in FL Studio."

