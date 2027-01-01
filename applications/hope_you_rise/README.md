# HopeYouRise application composition

HopeYouRise composes the HYR C17 deterministic game runtime with Reaper-owned gameplay, combat and presentation policy.

- `../../hyr/` — independently buildable simulation, physics, scene, animation, rollback and rendering engine.
- `combat.rpr` — versioned command, attack-profile and trusted-contact policy.
- `presentation_policy.rpr` — bounded sprite/animation presentation policy.
- `architecture_policy.rpr` — owner, event-flow, fixed-tick and replay-scope policy.
- `audio_policy.rpr` — deterministic sound-cue intent only; it does not process samples or call a device.
- Reaper's native mirrors expose tested combat, presentation and architecture adapters.

Audio production, DSP, mixing, mastering and playback modules are owned exclusively by VentuSample. HopeYouRise does not duplicate an audio runtime or host audio callback; this application composition consumes only non-audio engine services and exported content metadata.

The simulation and game-audio runtime do not require a network service or server dependency. This composition remains an unprivileged user-space application; no game code is loaded into the Duck kernel.


## Native product target

The integrated native product is exposed to Reaper consumers as `HopeYouRise::Runtime` from the repository root CMake build. It composes the existing HYR simulation/rendering core with the Reaper-owned combat, presentation and architecture contracts. Consumers do not need to link or reimplement those subsystems independently.

The portable HYR core remains separately available as `HopeYouRise::Core`; the optional SDL2 adapter remains `HopeYouRise::SDL`. The SDL2 host handles window/input/presentation only. Gameplay audio policy remains in Reaper and PCM rendering is provided by VentuSample.
