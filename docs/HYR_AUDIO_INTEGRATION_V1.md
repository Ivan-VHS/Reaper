# HopeYouRise Audio Provider Boundary

The PCM mixer and public C API are owned by VentuSample. The canonical provider is `include/ventusample/game_audio.h`, `src/game_audio.c`, and `tests/test_game_audio.c` in `Ivan-VHS/VentuSample`, API `ventusample.game-audio/v1`.

Reaper retains gameplay cue policy in `applications/hope_you_rise/audio_policy.rpr` under `hope-you-rise.audio/v1`. HYR contains no mixer, DSP callback or audio-device API. Its SDL host is limited to window, input, controller and visual presentation services.

Duck or another trusted host maps approved cue IDs to immutable decoded PCM buffers and owns physical device lifecycle. Audio failures are presentation-only and cannot change deterministic combat state.

See `docs/HOPE_YOU_RISE_AUDIO_RUNTIME_V1.md` for event flow, limits and device qualification requirements.
