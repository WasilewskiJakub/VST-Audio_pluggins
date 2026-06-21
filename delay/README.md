# Python Delay Prototype

This folder contains a simple delay effect with one main knob: delay time in
milliseconds.

Important limitation: FL Studio cannot import a plain Python script as a VST,
VST3, AU, or CLAP effect. The Python code here is a working audio prototype.
The importable FL Studio build is the small C++/JUCE VST3 wrapper in `Source/`,
which ports the same delay idea into a real plugin binary.

## What is included

- `src/pydelay/dsp.py` - reusable delay DSP core.
- `src/pydelay/live_app.py` - realtime standalone app with a browser knob UI.
- `src/pydelay/render_demo.py` - offline demo WAV renderer for quick testing.
- `Source/` - JUCE/C++ VST3 plugin wrapper for FL Studio.
- `tests/test_delay_dsp.py` - unit tests for the delay line.

## Run the offline demo

```bash
PYTHONPATH=src python3 -m pydelay.render_demo
```

It writes:

```text
build/demo_delay.wav
```

## Run the realtime app

The current pyenv Python already has `numpy` and `sounddevice` installed.

```bash
PYTHONPATH=src python3 -m pydelay.live_app
```

Then open:

```text
http://127.0.0.1:8765
```

Use the knob to change delay time. The app uses your default audio input and
output. On macOS, Python may need microphone permission.

## Test

```bash
PYTHONPATH=src python3 -m unittest discover -s tests
```

## FL Studio path

Build the VST3:

```bash
cmake -B build-plugin -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build-plugin --config Release
```

The plugin bundle should be created at:

```text
build-plugin/NFPythonDelay_artefacts/Release/VST3/NF Python Delay.vst3
```

For FL Studio on macOS, install it into:

```text
~/Library/Audio/Plug-Ins/VST3/
```

Then open FL Studio Plugin Manager and run a verified scan.

The VST3 part uses JUCE 8.0.6. JUCE is dual licensed; for anything beyond local
experiments, check whether AGPL or a commercial JUCE license fits your use.
