# HopeYouRise / Reaper integration v1

## Product decision

HopeYouRise is the game application and HYR its standalone C17 simulation/presentation runtime. Reaper owns declarative game and combat policy. Duck or another trusted platform host owns operating-system services. VentuSample is the sole audio-production, DSP, mix, mastering and playback workspace; HopeYouRise does not embed a parallel audio subsystem.

## Responsibility map

| Layer | Canonical owner | Contract |
|---|---|---|
| World/entity lifecycle, fixed ticks, collision, scene transforms and rollback | HYR | Standalone C17 runtime |
| CPU reference rendering, sprite presentation and render-technique catalog | HYR | Caller-owned buffers and renderer-neutral commands |
| Combat decisions, action windows, contact and AI policy | Reaper | `.rpr` contracts and native policy adapters |
| Input, clock, windows, surfaces, GPU and session rights | Duck / trusted platform host | Versioned host ABI |
| Audio authoring, DSP, sample playback, mixing, mastering and rendered content packs | VentuSample | Sole audio engine and authoring boundary |
| Asset metadata and application composition | HopeYouRise + Reaper | Stable identifiers and non-audio content contracts |

## Runtime flow

```text
Duck input/clock -> Reaper policy -> HYR fixed tick -> Reaper combat policy
                                      -> HYR scene/render pipeline -> Duck surface
VentuSample exported content -> host asset delivery -> HopeYouRise content identifiers
```

Simulation does not acquire devices, open files, create windows, allocate operating-system objects or make network requests. The HYR runtime contains no mixer, audio callback, player, audio-device access or game-audio policy module.

## Current delivery

- HYR and the Reaper combat/presentation adapters are separate C17 components.
- HYR includes the deterministic world, scene graph, CPU renderer, AABB physics, animation, rollback and optional SDL2 window/input/presentation host.
- VentuSample is the only audio authoring and playback codebase. Its exported content may be referenced by game metadata; no audio code is duplicated in HopeYouRise.
- Duck or another trusted host owns window, input, device and filesystem services.
- The game runtime is offline-first; networking is not silently introduced by the engine.

## Maturity

| Capability | Status |
|---|---|
| Fixed-step world, scene graph and deterministic state hash | Implemented in bounded C17 runtime |
| CPU software renderer and SDL2 accelerated 2D presenter | Implemented; not a production Vulkan/D3D/Metal backend |
| 2D AABB physics, collision correction and rollback primitives | Implemented with documented limits |
| Combat and sprite-presentation policy | Implemented as Reaper/native adapters |
| Complete playable game, authored levels/assets and editor workflow | Not yet release-complete |
| Audio production and playback | Solely VentuSample; no HYR runtime module |

HopeYouRise must not be described as a finished commercial game until a playable application, authored game content, full host workflow, platform packages and end-to-end playtesting are delivered.
