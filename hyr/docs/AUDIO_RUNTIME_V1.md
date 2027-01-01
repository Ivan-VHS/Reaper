# Audio runtime moved

This file is retained as a compatibility pointer. The PCM mixer and public C API have been consolidated into VentuSample.

Canonical provider:
- Repository: `Ivan-VHS/VentuSample`
- Public header: `include/ventusample/game_audio.h`
- Implementation: `src/game_audio.c`
- API: `ventusample.game-audio/v1`
- Tests: `tests/test_game_audio.c`

Reaper retains gameplay cue policy; HYR contains no mixer, DSP callback or audio-device code. See the Reaper repository `docs/HOPE_YOU_RISE_AUDIO_RUNTIME_V1.md` and VentuSample's `docs/GAME_AUDIO_RUNTIME_V1.md`.
