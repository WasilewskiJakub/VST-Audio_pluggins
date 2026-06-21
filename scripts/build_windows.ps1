param(
    [string]$Configuration = "Release",
    [string]$Generator = "Visual Studio 17 2022",
    [string]$Architecture = "x64"
)

$ErrorActionPreference = "Stop"

$Root = Resolve-Path (Join-Path $PSScriptRoot "..")
$DelaySource = Join-Path $Root "delay"
$TuneSource = Join-Path $Root "AutoTune NF"
$JuceDir = Join-Path $Root "vendor\JUCE"

if (-not (Test-Path (Join-Path $JuceDir "CMakeLists.txt"))) {
    throw "JUCE not found at $JuceDir. Run scripts/setup_juce.sh from WSL/Git Bash first."
}

$env:JUCE_DIR = $JuceDir

function Build-Plugin {
    param(
        [string]$Name,
        [string]$SourceDir,
        [string]$BuildDir
    )

    Write-Host "Configuring $Name..."
    cmake -S $SourceDir -B $BuildDir -G $Generator -A $Architecture

    Write-Host "Building $Name..."
    cmake --build $BuildDir --config $Configuration
}

Build-Plugin `
    -Name "NF Python Delay" `
    -SourceDir $DelaySource `
    -BuildDir (Join-Path $DelaySource "build-windows")

Build-Plugin `
    -Name "AuroraTune NF" `
    -SourceDir $TuneSource `
    -BuildDir (Join-Path $TuneSource "build-windows")

Write-Host "Windows VST3 build complete."

