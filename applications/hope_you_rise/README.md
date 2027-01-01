# HopeYouRise application composition

HopeYouRise composes the HYR C17 runtime with Reaper-owned game and combat policy.

- `../../hyr/` — independently buildable HYR engine runtime.
- `combat.rpr` — versioned command, attack-profile and trusted-contact policy.
- `presentation_policy.rpr` — bounded sprite/animation presentation policy.
- `architecture_policy.rpr` — fail-closed owner, event-flow, fixed-tick and replay-scope policy.
- Reaper's native mirror is `include/reaper/hope_you_rise_architecture.h` + `src/hope_you_rise_architecture.c`; tests are in `tests/test_hope_you_rise_architecture.c`.
- [HopeYouRise Architecture Standard](../../docs/HOPE_YOU_RISE_ARCHITECTURE_STANDARD_V1.md) defines the repository, ownership, test and delivery contracts.
- Native C17 libraries `reaper_hope_you_rise_combat` and `reaper_hope_you_rise_presentation` provide tested policy and presentation adapters.

The game audio module is separate from fixed-step simulation. The canonical HyrAudioEngine API provides up to 64 fixed voices, eight buses, float32 PCM playback, pitch/pan, looping, gain ramps, bounded SPSC command admission and runtime signal-character profiles. VentuSample remains the offline authoring, generation, DSP and mastering owner. Duck or another trusted host owns physical audio-device operations, decoded-asset workers, callback scheduling and device lifecycle.

The simulation and game-audio runtime do not require a network service or server dependency. This composition remains an unprivileged user-space application; no game code is loaded into the Duck kernel.
