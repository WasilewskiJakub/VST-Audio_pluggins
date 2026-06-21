from __future__ import annotations

from dataclasses import dataclass

import numpy as np


def _clamp(value: float, lower: float, upper: float) -> float:
    return max(lower, min(upper, value))


@dataclass
class DelaySettings:
    delay_ms: float = 320.0
    feedback: float = 0.35
    mix: float = 0.45


class Delay:
    """A small stereo-safe feedback delay line."""

    def __init__(
        self,
        sample_rate: float,
        channels: int = 2,
        max_delay_seconds: float = 2.0,
        settings: DelaySettings | None = None,
    ) -> None:
        if sample_rate <= 0:
            raise ValueError("sample_rate must be positive")
        if channels <= 0:
            raise ValueError("channels must be positive")
        if max_delay_seconds <= 0:
            raise ValueError("max_delay_seconds must be positive")

        self.sample_rate = float(sample_rate)
        self.channels = int(channels)
        self.max_delay_seconds = float(max_delay_seconds)
        self.max_delay_samples = int(round(self.sample_rate * self.max_delay_seconds))
        self.buffer = np.zeros((self.max_delay_samples + 1, self.channels), dtype=np.float32)
        self.write_index = 0

        settings = settings or DelaySettings()
        self.delay_ms = 0.0
        self.feedback = 0.0
        self.mix = 0.0
        self.set_delay_ms(settings.delay_ms)
        self.set_feedback(settings.feedback)
        self.set_mix(settings.mix)

    def reset(self) -> None:
        self.buffer.fill(0.0)
        self.write_index = 0

    def set_delay_ms(self, delay_ms: float) -> None:
        min_ms = 1.0
        max_ms = self.max_delay_seconds * 1000.0
        self.delay_ms = _clamp(float(delay_ms), min_ms, max_ms)

    def set_feedback(self, feedback: float) -> None:
        self.feedback = _clamp(float(feedback), 0.0, 0.95)

    def set_mix(self, mix: float) -> None:
        self.mix = _clamp(float(mix), 0.0, 1.0)

    @property
    def delay_samples(self) -> int:
        samples = int(round((self.delay_ms / 1000.0) * self.sample_rate))
        return max(1, min(self.max_delay_samples, samples))

    def process(self, input_block: np.ndarray) -> np.ndarray:
        block = np.asarray(input_block, dtype=np.float32)
        mono_input = False

        if block.ndim == 1:
            block = block.reshape((-1, 1))
            mono_input = True

        if block.ndim != 2:
            raise ValueError("input_block must be a 1D or 2D numpy array")
        if block.shape[1] != self.channels:
            raise ValueError(f"expected {self.channels} channels, got {block.shape[1]}")

        output = np.empty_like(block)
        buffer_len = self.buffer.shape[0]
        delay_samples = self.delay_samples
        feedback = self.feedback
        mix = self.mix
        dry = 1.0 - mix

        for frame_index in range(block.shape[0]):
            read_index = (self.write_index - delay_samples) % buffer_len
            delayed = self.buffer[read_index].copy()
            current = block[frame_index]

            self.buffer[self.write_index] = current + delayed * feedback
            output[frame_index] = current * dry + delayed * mix

            self.write_index = (self.write_index + 1) % buffer_len

        if mono_input:
            return output[:, 0]
        return output

