# HopeYouRise application composition

HopeYouRise composes the HYR C17 deterministic game runtime with Reaper-owned gameplay, combat and presentation policy.

- `../../hyr/` — independently buildable simulation, physics, scene, animation, rollback and rendering engine.
- `combat.rpr` — versioned command, attack-profile and trusted-contact policy.
- `presentation_policy.rpr` — bounded sprite/animation presentation policy.
- `architecture_policy.rpr` — owner, event-flow, fixed-tick and replay-scope policy.
- `audio_policy.rpr` — deterministic sound-cue intent only; it does not process samples or call a device.
- Reaper's native mirrors expose tested combat, presentation and architecture adapters.

Audio ownership is deliberately external to HYR: VentuSample produces and processes all sound assets; DAK resolves immutable PCM assets and streams them to the negotiated platform output. The DAK bridge is a bounded PCM output adapter only. Audio failures degrade to silence and cannot change combat results, simulation ticks or replay state.

The application contract remains foundation-stage. A complete game release still requires production assets, a packaged frontend, qualified accelerated rendering, persistent session/replay flows and platform-device verification. The game runs offline and does not execute inside the DAK kernel.
