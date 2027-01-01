# Reaper audio-domain ownership boundary

VentuSample is the sole audio production and DSP owner across the portfolio.

- **VentuSample** owns audio generation, sound design, synthesis, DSP graphs, editing, mixing, loudness analysis, mastering, offline rendering and PCM asset export.
- **Reaper** owns language/runtime and deterministic game sound-cue policy. It validates event semantics and may produce cue intent; it does not render samples or own audio-device state.
- **HopeYouRise / HYR** owns simulation, physics, rendering and animation only. The former HYR mixer/DSP runtime is retired.
- **DAK** owns physical device enumeration, stream negotiation, callback scheduling, device-loss recovery and output-format conversion. The HopeYouRise PCM bridge consumes immutable prepared PCM; it is not a mixer or renderer.

## Data boundary

VentuSample project -> offline render -> immutable PCM asset -> DAK asset registration -> negotiated platform output stream.

The platform callback performs bounded copying and float32/S16 format conversion only. It does not allocate, decode files, resample, synthesize, mix sources or apply effects. Source memory remains immutable until callbacks are stopped and joined.

Game sound is presentation-only. Missing assets, stale stream generations, finished clips, paused devices or provider failures degrade to silence; they must never change combat results, simulation ticks or replay hashes.
