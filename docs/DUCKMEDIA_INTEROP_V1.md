# DuckMedia interoperability contract v1.1

Reaper can describe and validate DuckMedia jobs, but it does not implement codecs, an audio callback, a device subsystem or playback engine. The native runtime belongs to Duck in DAK. A future Reaper FFI host may call the DuckMedia C ABI only when `media.*` capabilities have been explicitly granted.

The minimum compatible runtime is DuckMedia 0.1.1. It adds strict RIFF chunk/file boundary checks, Y4M chroma/header/truncation validation and monotonic audio/video master-clock updates. Reaper's source contract exposes the engine version floor and capabilities; it does not load native libraries automatically or copy codec code into the language runtime.

This preserves `AUDIO_DOMAIN_OWNERSHIP.md`: VentuSample remains the owner of creative audio generation, offline DSP, loudness analysis and sample-pack workflows; Duck owns system playback and codecs; Reaper owns its language, compiler, runtime and declarative integration contract.
