# HopeYouRise application composition

HopeYouRise composes the standalone HYR runtime with Reaper-owned game, presentation and audio policy.

- `../../hyr/` — independently buildable HYR engine runtime.
- `combat.rpr` — versioned command, attack-profile and trusted-contact policy.
- `presentation_policy.rpr` — bounded sprite/animation presentation policy.
- `audio_policy.rpr` — versioned five-bus scene, platform-profile, event and command policy.
- Native C17 libraries `reaper_hope_you_rise_combat` and `reaper_hope_you_rise_presentation` provide tested policy and presentation adapters.
- DAK's `dak_game_audio` C17 user-space library owns PCM mixing and the allocation-free callback renderer.

Reaper validates intent and capability admission; it does not own device access, codecs, the DSP callback or the native mixer. DAK's trusted host/Pytyliki provider owns device lifecycle and PCM transport. No game application or engine code is executed inside the DAK kernel.
