# HopeYouRise application composition

HopeYouRise composes the HYR C17 deterministic game runtime with Reaper-owned gameplay, combat and presentation policy.

- `../../hyr/` — independently buildable simulation, physics, scene, animation, rollback and rendering engine.
- `combat.rpr` — versioned command, attack-profile and trusted-contact policy.
- `presentation_policy.rpr` — bounded sprite/animation presentation policy.
- `architecture_policy.rpr` — owner, event-flow, fixed-tick and replay-scope policy.
- `audio_policy.rpr` — deterministic sound-cue intent only; it does not process samples or call a device.
- Reaper's native mirrors expose tested combat, presentation and architecture adapters.

HopeYouRise emits versioned gameplay sound-cue intents only; it does not own a mixer, DSP callback, PCM decoder, stream ring or audio-device code. VentuSample is the sole owner of audio authoring, rendering and processing modules. Duck owns physical device lifecycle and the trusted host adapter. A failed or delayed audio cue never changes deterministic combat state.

The simulation and game-audio runtime do not require a network service or server dependency. This composition remains an unprivileged user-space application; no game code is loaded into the Duck kernel.


## Native product target

The integrated native product is exposed to Reaper consumers as `HopeYouRise::Runtime` from the repository root CMake build. It composes the existing HYR simulation/rendering core with the Reaper-owned combat, presentation and architecture contracts. Consumers do not need to link or reimplement those subsystems independently.

The portable HYR core remains separately available as `HopeYouRise::Core`; the optional SDL2 adapter remains `HopeYouRise::SDL`. The SDL2 host handles window/input/presentation only. Gameplay audio policy remains in Reaper and PCM rendering is provided by VentuSample.
