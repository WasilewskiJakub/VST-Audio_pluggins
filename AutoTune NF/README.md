# AuroraTune NF

AuroraTune NF is an original CPU-only VST3 vocal pitch-correction plugin made
for modern rap, trap, R&B, and latino trap workflows. It is not an Antares clone
and does not copy Antares branding, UI, presets, or proprietary algorithms.

The folder name is `AutoTune NF` for the local project request, but the plugin
scans in a DAW as `AuroraTune NF`.

## Features

- Realtime monophonic vocal pitch correction.
- Key and scale selection: chromatic, major, natural minor, harmonic minor, and
  minor pentatonic.
- Retune speed, correction amount, snap, humanize, and formant-preserve controls.
- CPU-only vocal polish module: adaptive compression, air/exciter, saturation,
  and a tiny fixed-weight neural-style color stage.
- Modern presets/modes: Manual, Trap Hard, Rap Tight, Latin Minor, and Natural.
- Adaptive CPU policy: leaves cores for the DAW and avoids thread work on the
  realtime audio path unless a large multichannel block makes it worthwhile.
- VST3 build for FL Studio and other DAWs.

## Build

This project expects JUCE in one of these paths:

- `vendor/JUCE`
- `../vendor/JUCE`
- `../delay/vendor/JUCE`

From this folder:

```bash
cmake -B build-plugin -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build-plugin --config Release
```

The VST3 bundle is created at:

```text
build-plugin/AuroraTuneNF_artefacts/Release/VST3/AuroraTune NF.vst3
```

Install for FL Studio on macOS:

```bash
mkdir -p ~/Library/Audio/Plug-Ins/VST3
ditto "build-plugin/AuroraTuneNF_artefacts/Release/VST3/AuroraTune NF.vst3" \
  "$HOME/Library/Audio/Plug-Ins/VST3/AuroraTune NF.vst3"
codesign --force --deep --sign - "$HOME/Library/Audio/Plug-Ins/VST3/AuroraTune NF.vst3"
```

Then scan plugins in FL Studio Plugin Manager.

## Notes

This is a strong first production-oriented build, not a finished commercial
replacement for mature pitch-correction products that have years of algorithmic
R&D behind them. The current engine is optimized for low-latency creative
hard-tune and tight rap vocal use. The most valuable next steps are MIDI note
targeting, offline graph editing, and a trained ONNX/RTNeural model for vocal
timbre enhancement.

