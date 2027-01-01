# HYR Audio Engine v1

The canonical audio implementation and contract are maintained in
[docs/AUDIO_ENGINE_V1.md](docs/AUDIO_ENGINE_V1.md).

Use the public C17 API in `include/hyr/audio.h` and implementation in
`src/audio.c`. The supported runtime is `HyrAudioEngine`, which renders
caller-owned interleaved float32 buffers through `hyr_audio_render_f32`.

This file is retained as a stable documentation entry point for existing links.
