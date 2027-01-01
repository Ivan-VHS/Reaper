# HopeYouRise PCM output boundary v2

HopeYouRise emits deterministic sound-cue intent; it does not contain a mixer, sample renderer, resampler, effects chain or audio-device callback.

## Ownership

- **VentuSample:** sole portfolio owner of audio production, synthesis, editing, effects, mixing, analysis, mastering and PCM-ready content export.
- **Reaper:** validates the game event, cue identity, sequence and bounded presentation policy. A cue is not a device capability.
- **DAK user space:** resolves a cue to an immutable PCM asset and uses `dak.hope-you-rise.pcm-output/v2` to stream it to an already-negotiated endpoint.
- **DAK platform provider:** owns physical device enumeration, stream negotiation, callback scheduling, device-loss handling and recovery.
- **HYR:** owns simulation and renderer-neutral presentation only.

## PCM output contract

The DAK bridge accepts immutable interleaved float32 or signed-16 PCM in mono or stereo. Source sample rate and channel count must match the negotiated output stream. It supports bounded callback periods, stream-generation validation, open/running/paused/faulted/closed states, one-shot or looping source playback, and float32/S16 format conversion.

The bridge deliberately does not decode files, allocate in callbacks, resample, synthesize, mix multiple sources or apply effects. Source memory remains borrowed and immutable until the provider has paused/stopped and joined the callback. A stale generation, missing source, paused stream or finished one-shot emits silence. No audio operation may change combat state or deterministic replay.

## Asset path

VentuSample project -> offline DSP/render -> immutable PCM export -> DAK asset registration -> DAK PCM output host -> platform provider.

The current boundary does not claim that a packaged asset database, automatic import of arbitrary codecs, hot-reload, multi-stream mixing or a physical audio device driver has been completed. Those require separate versioned contracts and target evidence.
