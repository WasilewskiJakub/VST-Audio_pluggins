# NeuralForge VST

This repo contains two JUCE/C++ VST3 audio plugins plus the original Python
prototype for the delay:

- `delay` - `NF Python Delay`, a simple stereo delay VST3.
- `AutoTune NF` - `AuroraTune NF`, an original CPU-only pitch-correction and
  vocal-polish VST3 designed for modern rap/trap/latino trap workflows.

The plugins are not Antares products and do not copy Antares branding, UI, or
proprietary algorithms.

## Current Mac Install Locations

The latest local macOS builds were installed here:

```text
~/Library/Audio/Plug-Ins/VST3/NF Python Delay.vst3
~/Library/Audio/Plug-Ins/VST3/AuroraTune NF.vst3
```

## Windows / WSL Handoff

Read this before switching machines:

[WINDOWS_WSL_HANDOFF.md](WINDOWS_WSL_HANDOFF.md)

Short version: use WSL for editing and Git, but build the Windows VST3 binaries
with the Windows toolchain. A normal Linux build inside WSL will not load in
Windows FL Studio.

## Setup JUCE

JUCE is not committed to this repo. Fetch it after cloning:

```bash
./scripts/setup_juce.sh
```

This clones JUCE 8.0.6 into:

```text
vendor/JUCE
```

## Build On macOS

```bash
cmake -B delay/build-plugin -S delay -DCMAKE_BUILD_TYPE=Release
cmake --build delay/build-plugin --config Release

cmake -B "AutoTune NF/build-plugin" -S "AutoTune NF" -DCMAKE_BUILD_TYPE=Release
cmake --build "AutoTune NF/build-plugin" --config Release
```

## Build On Windows

Install Visual Studio 2022 with the C++ desktop workload, Git, and CMake. Then
from PowerShell at the repo root:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build_windows.ps1
```

To also install into the Windows VST3 folder:

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\install_windows_vst3.ps1
```

Then open FL Studio Plugin Manager and rescan plugins.

