# HopeYouRise application composition

HopeYouRise composes the HYR C17 runtime with Reaper-owned game and combat policy.

- `../../hyr/` — independently buildable HYR engine runtime.
- `combat.rpr` — versioned command, attack-profile and trusted-contact policy.
- `presentation_policy.rpr` — bounded sprite/animation presentation policy.
- `architecture_policy.rpr` — fail-closed owner, event-flow, fixed-tick and replay-scope policy.
- Reaper's native mirror is `include/reaper/hope_you_rise_architecture.h` + `src/hope_you_rise_architecture.c`; tests are in `tests/test_hope_you_rise_architecture.c`.
- [HopeYouRise Architecture Standard](../../docs/HOPE_YOU_RISE_ARCHITECTURE_STANDARD_V1.md) defines the repository, ownership, test and delivery contracts.
- Native C17 libraries `reaper_hope_you_rise_combat` and `reaper_hope_you_rise_presentation` provide tested policy and presentation adapters.

HopeYouRise emits versioned gameplay sound-cue intents only; it does not own a mixer, DSP callback, PCM decoder, stream ring or audio-device code. VentuSample is the sole owner of audio authoring, rendering and processing modules. Duck owns physical device lifecycle and the trusted host adapter. A failed or delayed audio cue never changes deterministic combat state.

The game remains fully playable offline. No network audio service or server dependency is introduced. No game application or engine code is executed inside the DAK kernel.
