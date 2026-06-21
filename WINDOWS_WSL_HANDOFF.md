# Windows / WSL Handoff

This project can be edited comfortably in WSL, but Windows FL Studio needs
Windows VST3 binaries. Do not expect a plugin compiled by Linux GCC/Clang inside
WSL to load in FL Studio for Windows.

## Recommended Workflow

1. Clone this repo onto the Windows filesystem, for example:

   ```text
   C:\Users\<you>\Code\neuralforge-vst
   ```

2. Open the same folder from WSL through `/mnt/c/...` for Codex/editing.

3. Fetch JUCE from WSL or PowerShell:

   ```bash
   ./scripts/setup_juce.sh
   ```

4. Build Windows VST3 binaries using Windows CMake + Visual Studio:

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\scripts\build_windows.ps1
   ```

5. Install VST3 bundles into the Windows common VST3 folder:

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\scripts\install_windows_vst3.ps1
   ```

6. In FL Studio:

   - Open `Options -> Manage plugins`.
   - Confirm `C:\Program Files\Common Files\VST3` is in plugin search paths.
   - Run `Find installed plugins`.
   - Search for `NF Python Delay` and `AuroraTune NF`.

## Why Not Build Directly In WSL?

WSL produces Linux binaries by default. Windows FL Studio expects Windows VST3
bundles containing Windows binaries. Use WSL for source work, tests, Git, and
automation, then invoke Windows tooling for final plugin builds.

## Expected Windows Build Outputs

After running `scripts/build_windows.ps1`:

```text
delay/build-windows/NFPythonDelay_artefacts/Release/VST3/NF Python Delay.vst3
AutoTune NF/build-windows/AuroraTuneNF_artefacts/Release/VST3/AuroraTune NF.vst3
```

Installed Windows VST3 location:

```text
C:\Program Files\Common Files\VST3\NF Python Delay.vst3
C:\Program Files\Common Files\VST3\AuroraTune NF.vst3
```

Writing to `C:\Program Files\Common Files\VST3` may require an elevated
PowerShell window.

## Toolchain Checklist

Install on Windows:

- Visual Studio 2022 Community or newer.
- Workload: `Desktop development with C++`.
- CMake, either through Visual Studio or standalone.
- Git.
- FL Studio with VST3 plugin scanning enabled.

Useful checks from PowerShell:

```powershell
cmake --version
git --version
where cmake
```

## Project Notes For The Next Codex Session

- The repo root should contain `delay`, `AutoTune NF`, `scripts`, and `vendor`.
- JUCE is expected at `vendor/JUCE`.
- `delay/CMakeLists.txt` and `AutoTune NF/CMakeLists.txt` both search for shared
  JUCE.
- `AutoTune NF` has a space in the folder name; always quote it in shell
  commands.
- Keep build directories out of Git.
- Do not commit generated VST3 bundles unless we intentionally make a release
  artifact.

## Next Engineering Steps

Priority work for `AuroraTune NF` on Windows:

- Add MIDI note targeting for hard melody control.
- Add key detection / scale suggestion as an offline or background analysis
  path, not inside the realtime callback.
- Add proper preset management for rap/trap/latino trap vocal chains.
- Add stress tests for realtime CPU and denormal behavior.
- Consider ONNX Runtime or RTNeural only after the classic DSP path is stable.
  Any ML model must be CPU-only, bounded-latency, and not allocate in the audio
  callback.

