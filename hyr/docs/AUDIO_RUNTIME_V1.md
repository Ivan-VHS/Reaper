# Audio runtime v1 — superseded contract

This historical runtime note described an earlier mixer shape that is not
present in the current source tree. It is retained so existing links do not
break; do not implement against the old 32-voice/PCM16 API.

The canonical contract is [AUDIO_ENGINE_V1.md](AUDIO_ENGINE_V1.md). The
supported implementation is `include/hyr/audio.h` plus `src/audio.c`:
`HyrAudioEngine`, float32 PCM clips, 64 fixed voice slots, 8 buses and the
bounded `hyr_audio_render_f32` callback.

The SDL2 adapter in `src/sdl_host.c` uses that same engine. No second
`HyrAudioMixer` implementation is maintained.
