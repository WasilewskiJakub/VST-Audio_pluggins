from __future__ import annotations

import sys
import unittest
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))

from pydelay import Delay  # noqa: E402


class DelayTests(unittest.TestCase):
    def test_impulse_repeats_at_delay_interval(self) -> None:
        delay = Delay(sample_rate=10, channels=1, max_delay_seconds=1.0)
        delay.set_delay_ms(200.0)
        delay.set_feedback(0.5)
        delay.set_mix(1.0)

        x = np.zeros(8, dtype=np.float32)
        x[0] = 1.0

        y = delay.process(x)

        self.assertAlmostEqual(float(y[0]), 0.0)
        self.assertAlmostEqual(float(y[2]), 1.0)
        self.assertAlmostEqual(float(y[4]), 0.5)
        self.assertAlmostEqual(float(y[6]), 0.25)

    def test_delay_time_is_clamped_to_buffer(self) -> None:
        delay = Delay(sample_rate=1000, channels=1, max_delay_seconds=0.1)
        delay.set_delay_ms(9999.0)

        self.assertEqual(delay.delay_samples, 100)

    def test_stereo_shape_is_preserved(self) -> None:
        delay = Delay(sample_rate=44100, channels=2)
        x = np.zeros((128, 2), dtype=np.float32)

        y = delay.process(x)

        self.assertEqual(y.shape, x.shape)


if __name__ == "__main__":
    unittest.main()

