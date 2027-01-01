# HopeYouRise application composition

HopeYouRise composes the HYR C17 runtime with Reaper-owned game and combat policy.

- `../../hyr/` — independently buildable HYR engine runtime.
- `combat.rpr` — versioned command, attack-profile and trusted-contact policy.
- `presentation_policy.rpr` — bounded sprite/animation presentation policy.
- `architecture_policy.rpr` — fail-closed owner, event-flow, fixed-tick and replay-scope policy.
- Reaper's native mirror is `include/reaper/hope_you_rise_architecture.h` + `src/hope_you_rise_architecture.c`; tests are in `tests/test_hope_you_rise_architecture.c`.
- [HopeYouRise Architecture Standard](../../docs/HOPE_YOU_RISE_ARCHITECTURE_STANDARD_V1.md) defines the repository, ownership, test and delivery contracts.
- Native C17 libraries `reaper_hope_you_rise_combat` and `reaper_hope_you_rise_presentation` provide tested policy and presentation adapters.

Audio production, DSP, mixing, mastering and playback modules are owned exclusively by VentuSample. HopeYouRise does not duplicate an audio runtime or host audio callback; this application composition consumes only non-audio engine services and exported content metadata.

The runtime and its policy tests are designed to operate offline; no network audio service or server dependency is introduced. This repository currently delivers the engine/runtime and application policy composition, not a finished playable game executable or a release-complete game-content package. A production game release still needs authored levels and assets, a complete host/editor workflow, verified platform packaging, and end-to-end playtesting. No game application or engine code is executed inside the Duck kernel.
