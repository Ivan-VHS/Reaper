# HopeYouRise application composition

HopeYouRise composes the HYR C17 deterministic game runtime with Reaper-owned gameplay, combat and presentation policy.

- `../../hyr/` — independently buildable simulation, physics, scene, animation, rollback and rendering engine.
- `combat.rpr` — versioned command, attack-profile and trusted-contact policy.
- `presentation_policy.rpr` — bounded sprite/animation presentation policy.
- `architecture_policy.rpr` — owner, event-flow, fixed-tick and replay-scope policy.
- `audio_policy.rpr` — deterministic sound-cue intent only; it does not process samples or call a device.
- Reaper's native mirrors expose tested combat, presentation and architecture adapters.

The game audio module is separate from the fixed-step simulation. It exposes PCM clip playback, a caller-owned music stream ring, eight mix buses, priority voice allocation, smooth per-voice gain/fade controls, a master peak guard and runtime sonic profiles. VentuSample remains the offline authoring/content pipeline. Duck or another host owns physical audio-device operations, decoding workers, callback scheduling and output conversion.

The runtime and its policy tests are designed to operate offline; no network audio service or server dependency is introduced. This repository currently delivers the engine/runtime and application policy composition, not a finished playable game executable or a release-complete game-content package. A production game release still needs authored levels and assets, a complete host/editor workflow, verified platform packaging, and end-to-end playtesting. No game application or engine code is executed inside the Duck kernel.
