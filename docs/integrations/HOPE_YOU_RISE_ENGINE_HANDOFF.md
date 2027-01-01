# HopeYouRise engine contract handoff

HopeYouRise is the reusable game engine and owns its native runtime, world, renderer, resource and editor/engine ABI implementation. Potreby is the separate consuming game.

The detailed engine architecture lives in [Ivan-VHS/HopeYouRise/docs/architecture/HYR_ENGINE_TECHNICAL_ARCHITECTURE_V1.md](https://github.com/Ivan-VHS/HopeYouRise/blob/main/docs/architecture/HYR_ENGINE_TECHNICAL_ARCHITECTURE_V1.md).

Reaper owns language semantics, deterministic policy, game-domain contracts and cross-repository planning—not a second native engine. Delivery is governed by the canonical portfolio tasks HYR-001–HYR-006 and POT-001–POT-005 in [SOVEREIGN-ROADMAP.md](../SOVEREIGN-ROADMAP.md).

A Reaper schema or policy contract does not prove that a renderer, GPU backend, asset file provider or device service is implemented. Consumer builds and target-specific evidence are required.
