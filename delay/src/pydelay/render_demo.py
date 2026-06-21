from __future__ import annotations

import argparse
import wave
from pathlib import Path

import numpy as np

from .dsp import Delay, DelaySettings


def write_wav(path: Path, audio: np.ndarray, sample_rate: int) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    clipped = np.clip(audio, -1.0, 1.0)
    pcm = (clipped * 32767.0).astype("<i2")

    with wave.open(str(path), "wb") as wav:
        wav.setnchannels(audio.shape[1])
        wav.setsampwidth(2)
        wav.setframerate(sample_rate)
        wav.writeframes(pcm.tobytes())


def make_demo_input(duration_seconds: float, sample_rate: int) -> np.ndarray:
    frames = int(duration_seconds * sample_rate)
    audio = np.zeros((frames, 2), dtype=np.float32)

    click_spacing = int(0.5 * sample_rate)
    click_len = int(0.015 * sample_rate)
    click = np.hanning(click_len).astype(np.float32) * 0.8

    for start in range(int(0.08 * sample_rate), frames - click_len, click_spacing):
        audio[start : start + click_len, 0] += click
        audio[start : start + click_len, 1] += click

    return audio


def render(delay_ms: float, feedback: float, mix: float, output: Path) -> None:
    sample_rate = 44100
    source = make_demo_input(3.0, sample_rate)
    delay = Delay(
        sample_rate,
        channels=2,
        settings=DelaySettings(delay_ms=delay_ms, feedback=feedback, mix=mix),
    )
    processed = delay.process(source)
    write_wav(output, processed, sample_rate)


def main() -> int:
    parser = argparse.ArgumentParser(description="Render a demo WAV through the Python delay")
    parser.add_argument("--delay-ms", type=float, default=320.0)
    parser.add_argument("--feedback", type=float, default=0.45)
    parser.add_argument("--mix", type=float, default=0.55)
    parser.add_argument("--output", type=Path, default=Path("build/demo_delay.wav"))
    args = parser.parse_args()

    render(args.delay_ms, args.feedback, args.mix, args.output)
    print(f"Wrote {args.output}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

