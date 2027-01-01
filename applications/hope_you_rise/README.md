# HopeYouRise application composition

HopeYouRise composes the standalone HYR runtime with Reaper-owned game, presentation and audio policy.

- `../../hyr/` — independently buildable HYR engine runtime.
- `combat.rpr` — versioned command, attack-profile and trusted-contact policy.
- `presentation_policy.rpr` — bounded sprite/animation presentation policy.
- `audio_policy.rpr` — versioned five-bus scene, platform-profile, event and command policy.
- Native C17 libraries `reaper_hope_you_rise_combat` and `reaper_hope_you_rise_presentation` provide tested policy and presentation adapters.
- DAK's `dak_game_audio` C17 user-space library owns PCM mixing and the allocation-free callback renderer.

The game audio module is separate from fixed-step simulation. The canonical HyrAudioEngine API provides up to 64 fixed voices, eight buses, float32 PCM playback, pitch/pan, looping, gain ramps, bounded SPSC command admission and runtime signal-character profiles. VentuSample remains the offline authoring, generation, DSP and mastering owner. Duck or another trusted host owns physical audio-device operations, decoded-asset workers, callback scheduling and device lifecycle.

The simulation and game-audio runtime do not require a network service or server dependency. This composition remains an unprivileged user-space application; no game code is loaded into the Duck kernel.
