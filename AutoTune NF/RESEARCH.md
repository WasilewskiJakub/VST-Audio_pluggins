# Research Notes

The implementation focuses on common expectations found in current vocal tuning
tools and producer discussions:

- Fast retune speed is essential for modern hard-tuned rap/trap vocals.
- Humanize/elastic controls matter because hard correction can destroy slides,
  sustained-note motion, vibrato, and emotional delivery.
- Key and scale setup must be fast. Minor and harmonic minor are common defaults
  for darker trap/latino trap hooks.
- Low latency matters because vocalists often monitor through the tuner while
  recording.
- Formant and vocal tone controls are expected because pitch shifting alone can
  thin or cartoon the voice.
- CPU usage must stay predictable. A DAW already parallelizes tracks and mixer
  inserts, so spawning many realtime workers per plugin instance can make large
  sessions worse rather than better.

Sources reviewed:

- Antares public product materials and product reporting around AutoTune 2026.
- MusicRadar coverage of AutoTune 2026 performance/UI changes.
- MusicRadar HeadRush VX5 review for user-facing Retune Speed/Humanize behavior
  and live-performance pain points.
- Pitchfork's history of Auto-Tune as a creative effect in pop, rap, R&B, and
  trap.
- MusicRadar coverage of Universal Audio Topline Vocal Tune for current market
  expectations: ultra-low latency, natural/hard modes, formant shift, MIDI
  repitching, key finder, and custom scales.

