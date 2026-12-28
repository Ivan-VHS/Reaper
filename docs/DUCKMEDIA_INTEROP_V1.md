# DuckMedia interoperability contract v1

Reaper can describe and validate DuckMedia jobs, but it does not implement codecs, an audio callback, a device subsystem or playback engine. The native runtime belongs to Duck in DAK. A future Reaper FFI host may call the DuckMedia C ABI only when `media.*` capabilities have been explicitly granted.

This boundary is compatible with `AUDIO_DOMAIN_OWNERSHIP.md`: VentuSample remains the owner of creative audio generation, offline DSP, loudness analysis and sample-pack workflows; Duck owns system media playback and codecs; Reaper owns its language, compiler, runtime and declarative integration contract.

The current native baseline covers WAV PCM and Y4M/YUV420P. Unsupported codecs/containers must remain unsupported until an implementation and conformance evidence are published by the DuckMedia owner.
