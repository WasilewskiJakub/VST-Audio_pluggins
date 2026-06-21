from __future__ import annotations

import argparse
import json
import sys
import threading
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlparse

import numpy as np

from .dsp import Delay, DelaySettings


HTML = r"""<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Python Delay</title>
  <style>
    :root {
      color-scheme: dark;
      --bg: #15171a;
      --panel: #20252b;
      --text: #f2f4f8;
      --muted: #9aa4b2;
      --accent: #28c084;
      --accent-2: #f2b84b;
    }
    * { box-sizing: border-box; }
    body {
      margin: 0;
      min-height: 100vh;
      display: grid;
      place-items: center;
      background: radial-gradient(circle at 50% 0%, #2b3139 0, var(--bg) 46%);
      color: var(--text);
      font-family: Inter, ui-sans-serif, system-ui, -apple-system, BlinkMacSystemFont, sans-serif;
    }
    main {
      width: min(92vw, 420px);
      padding: 28px;
      border: 1px solid #333b44;
      border-radius: 8px;
      background: color-mix(in srgb, var(--panel) 88%, black);
      box-shadow: 0 28px 80px rgb(0 0 0 / 35%);
    }
    h1 {
      margin: 0 0 24px;
      font-size: 22px;
      font-weight: 700;
      letter-spacing: 0;
    }
    .knob-wrap {
      display: grid;
      justify-items: center;
      gap: 16px;
      padding: 12px 0 4px;
    }
    .knob {
      width: 210px;
      aspect-ratio: 1;
      border-radius: 50%;
      position: relative;
      cursor: grab;
      touch-action: none;
      background:
        radial-gradient(circle at 50% 58%, #323a43 0 44%, transparent 45%),
        conic-gradient(from -135deg, var(--accent) 0deg, var(--accent-2) var(--angle), #3f4650 var(--angle), #3f4650 270deg, transparent 270deg);
      border: 1px solid #49515d;
      box-shadow: inset 0 0 34px rgb(0 0 0 / 45%), 0 16px 36px rgb(0 0 0 / 30%);
    }
    .knob:active { cursor: grabbing; }
    .marker {
      position: absolute;
      left: 50%;
      top: 50%;
      width: 4px;
      height: 72px;
      border-radius: 999px;
      background: var(--text);
      transform-origin: 50% 92px;
      transform: translate(-50%, -92px) rotate(var(--rotation));
      box-shadow: 0 0 16px rgb(255 255 255 / 28%);
    }
    .readout {
      min-height: 54px;
      display: grid;
      align-content: center;
      justify-items: center;
    }
    .value {
      font-size: 34px;
      line-height: 1;
      font-variant-numeric: tabular-nums;
      font-weight: 700;
    }
    .label {
      margin-top: 8px;
      color: var(--muted);
      font-size: 13px;
      text-transform: uppercase;
      letter-spacing: .08em;
    }
    .status {
      margin-top: 22px;
      padding-top: 16px;
      border-top: 1px solid #343b44;
      color: var(--muted);
      font-size: 13px;
      line-height: 1.5;
    }
  </style>
</head>
<body>
  <main>
    <h1>Python Delay</h1>
    <section class="knob-wrap">
      <div id="knob" class="knob" style="--angle: 94deg; --rotation: -41deg;">
        <div class="marker"></div>
      </div>
      <div class="readout">
        <div id="value" class="value">320 ms</div>
        <div class="label">Delay Time</div>
      </div>
    </section>
    <div class="status">Realtime audio uses the default input and output devices.</div>
  </main>
  <script>
    const knob = document.getElementById("knob");
    const value = document.getElementById("value");
    const minMs = 40;
    const maxMs = 900;
    let delayMs = 320;
    let pending = false;

    function clamp(v, lo, hi) {
      return Math.max(lo, Math.min(hi, v));
    }

    function setUi(ms) {
      delayMs = clamp(ms, minMs, maxMs);
      const norm = (delayMs - minMs) / (maxMs - minMs);
      const sweep = norm * 270;
      knob.style.setProperty("--angle", `${sweep}deg`);
      knob.style.setProperty("--rotation", `${-135 + sweep}deg`);
      value.textContent = `${Math.round(delayMs)} ms`;
    }

    async function send(ms) {
      if (pending) return;
      pending = true;
      try {
        await fetch(`/set?delay_ms=${encodeURIComponent(ms.toFixed(2))}`);
      } finally {
        setTimeout(() => pending = false, 24);
      }
    }

    function updateFromPointer(event) {
      const rect = knob.getBoundingClientRect();
      const cx = rect.left + rect.width / 2;
      const cy = rect.top + rect.height / 2;
      const x = event.clientX - cx;
      const y = event.clientY - cy;
      let deg = Math.atan2(y, x) * 180 / Math.PI + 90;
      if (deg < -180) deg += 360;
      if (deg > 180) deg -= 360;
      const clamped = clamp(deg, -135, 135);
      const norm = (clamped + 135) / 270;
      const ms = minMs + norm * (maxMs - minMs);
      setUi(ms);
      send(delayMs);
    }

    knob.addEventListener("pointerdown", (event) => {
      knob.setPointerCapture(event.pointerId);
      updateFromPointer(event);
    });
    knob.addEventListener("pointermove", (event) => {
      if (event.buttons) updateFromPointer(event);
    });

    fetch("/state")
      .then(r => r.json())
      .then(data => setUi(data.delay_ms || delayMs))
      .catch(() => setUi(delayMs));
  </script>
</body>
</html>
"""


class SharedState:
    def __init__(self, settings: DelaySettings) -> None:
        self.delay_ms = settings.delay_ms
        self.feedback = settings.feedback
        self.mix = settings.mix

    def as_dict(self) -> dict[str, float]:
        return {
            "delay_ms": float(self.delay_ms),
            "feedback": float(self.feedback),
            "mix": float(self.mix),
        }


def make_handler(state: SharedState) -> type[BaseHTTPRequestHandler]:
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self) -> None:
            parsed = urlparse(self.path)

            if parsed.path == "/":
                body = HTML.encode("utf-8")
                self.send_response(200)
                self.send_header("Content-Type", "text/html; charset=utf-8")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
                return

            if parsed.path == "/state":
                self._send_json(state.as_dict())
                return

            if parsed.path == "/set":
                params = parse_qs(parsed.query)
                if "delay_ms" in params:
                    state.delay_ms = max(1.0, min(2000.0, float(params["delay_ms"][0])))
                self._send_json(state.as_dict())
                return

            self.send_error(404)

        def log_message(self, format: str, *args: object) -> None:
            return

        def _send_json(self, data: dict[str, float]) -> None:
            body = json.dumps(data).encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

    return Handler


def parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description="Realtime Python delay prototype")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--sample-rate", type=float, default=44100.0)
    parser.add_argument("--block-size", type=int, default=256)
    parser.add_argument("--channels", type=int, default=2)
    parser.add_argument("--delay-ms", type=float, default=320.0)
    parser.add_argument("--feedback", type=float, default=0.35)
    parser.add_argument("--mix", type=float, default=0.45)
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv or sys.argv[1:])
    settings = DelaySettings(delay_ms=args.delay_ms, feedback=args.feedback, mix=args.mix)
    state = SharedState(settings)
    delay = Delay(args.sample_rate, channels=args.channels, settings=settings)

    try:
        import sounddevice as sd
    except ImportError as exc:
        print("sounddevice is required for realtime audio.", file=sys.stderr)
        print("Install with: python3 -m pip install -r requirements.txt", file=sys.stderr)
        raise SystemExit(2) from exc

    server = ThreadingHTTPServer((args.host, args.port), make_handler(state))
    server_thread = threading.Thread(target=server.serve_forever, daemon=True)
    server_thread.start()

    def callback(indata: np.ndarray, outdata: np.ndarray, frames: int, time_info: object, status: object) -> None:
        if status:
            print(status, file=sys.stderr)
        delay.set_delay_ms(state.delay_ms)
        delay.set_feedback(state.feedback)
        delay.set_mix(state.mix)
        outdata[:] = delay.process(indata)

    url = f"http://{args.host}:{args.port}"
    print(f"Python Delay is running: {url}")
    print("Press Ctrl+C to stop.")

    try:
        with sd.Stream(
            samplerate=args.sample_rate,
            blocksize=args.block_size,
            channels=args.channels,
            dtype="float32",
            callback=callback,
        ):
            threading.Event().wait()
    except KeyboardInterrupt:
        print("\nStopping.")
    finally:
        server.shutdown()
        server.server_close()

    return 0


if __name__ == "__main__":
    raise SystemExit(main())

