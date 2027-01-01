# HopeYouRise application composition

HopeYouRise composes the standalone HYR runtime with Reaper-owned game, presentation and audio policy.

- `../../hyr/` — independently buildable HYR engine runtime.
- `combat.rpr` — versioned command, attack-profile and trusted-contact policy.
- `presentation_policy.rpr` — bounded sprite/animation presentation policy.
- `audio_policy.rpr` — versioned five-bus scene, platform-profile, event and command policy.
- Native C17 libraries `reaper_hope_you_rise_combat` and `reaper_hope_you_rise_presentation` provide tested policy and presentation adapters.
- DAK's `dak_game_audio` C17 user-space library owns PCM mixing and the allocation-free callback renderer.

The game audio implementation is owned by VentuSample through the versioned `ventusample.game-audio/v1` API (`Ivan-VHS/VentuSample`). Reaper validates gameplay cue metadata and sequence ordering; HYR emits no PCM and contains no mixer or audio-device callback. A trusted DAK host resolves approved cue IDs to immutable decoded buffers and handles physical device lifecycle. Audio remains presentation-only and never changes combat or simulation state.

The simulation and game-audio runtime do not require a network service or server dependency. This composition remains an unprivileged user-space application; no game code is loaded into the Duck kernel.
