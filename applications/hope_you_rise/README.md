# HopeYouRise application composition

HopeYouRise composes the HYR C17 runtime with Reaper-owned game and combat policy.

- `../../hyr/` — independently buildable HYR engine runtime.
- `combat.rpr` — versioned command, attack-profile and trusted-contact policy.
- `presentation_policy.rpr` — bounded sprite/animation presentation policy.
- `architecture_policy.rpr` — fail-closed owner, event-flow, fixed-tick and replay-scope policy.
- Reaper's native mirror is `include/reaper/hope_you_rise_architecture.h` + `src/hope_you_rise_architecture.c`; tests are in `tests/test_hope_you_rise_architecture.c`.
- [HopeYouRise Architecture Standard](../../docs/HOPE_YOU_RISE_ARCHITECTURE_STANDARD_V1.md) defines the repository, ownership, test and delivery contracts.
- Native C17 libraries `reaper_hope_you_rise_combat` and `reaper_hope_you_rise_presentation` provide tested policy and presentation adapters.

The game audio implementation is owned by VentuSample through the versioned `ventusample.game-audio/v1` API (`Ivan-VHS/VentuSample`). Reaper validates gameplay cue metadata and sequence ordering; HYR emits no PCM and contains no mixer or audio-device callback. Duck or another trusted host resolves approved cue IDs to immutable decoded buffers and handles physical device lifecycle. Audio remains presentation-only and never changes combat or simulation state.

The simulation and game-audio runtime do not require a network service or server dependency. This composition remains an unprivileged user-space application; no game code is loaded into the Duck kernel.


## Native product target

The integrated native product is exposed to Reaper consumers as `HopeYouRise::Runtime` from the repository root CMake build. It composes the existing HYR simulation/rendering core with the Reaper-owned combat, presentation and architecture contracts. Consumers do not need to link or reimplement those subsystems independently.

The portable HYR core remains separately available as `HopeYouRise::Core`; the optional SDL2 adapter remains `HopeYouRise::SDL`. The SDL2 host handles window/input/presentation only. Gameplay audio policy remains in Reaper and PCM rendering is provided by VentuSample.
