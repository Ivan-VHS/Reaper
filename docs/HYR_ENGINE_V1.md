# HopeYouRise (HYR) Engine v1 — canonical identity and implementation

**Project:** HopeYouRise (HYR)  
**Product type:** general-purpose game engine only  
**Native implementation:** standalone C17 library in hyr/  
**Language/policy:** Reaper  
**Host/platform integration:** DAK user space  
**Current maturity:** deterministic runtime foundation plus fixed-point scene, projection, collision-contact and animation-timeline subsystems. GPU, asset I/O and production host providers remain separate gates.

## 1. Canonical identity

**HYR is only a game engine. It is not a standalone game and it does not own a game's roster, characters, moves, arenas, campaign, story, or game-specific balance.**

Games built with HYR own their domain data and gameplay. HYR supplies reusable world/runtime, simulation, scene, collision, rendering, presentation and tooling capabilities. Potreby is a separate consuming game, not a component or product mode of HYR.

The direction is one shared architecture for 2D, 2.5D and 3D: projection, camera, physics and render paths are selectable capabilities over common runtime contracts, not three unrelated engines.

## 2. Ownership and integration boundaries

| Area | Canonical owner | Responsibility |
|---|---|---|
| Engine runtime | HYR C17 | Bounded world, scene hierarchy, fixed-step advancement, collision primitives, CPU reference renderer and deterministic animation clock |
| Language/game policy | Reaper | Versioned language contracts, gameplay policy, scene/pipeline descriptors, command validation and conformance tests |
| Native host | DAK user space | Session lifecycle, capability checks, clock/input providers, windows/surfaces and presentation callbacks |
| Hardware mechanisms | DAK platform services / qualified native providers | Device, GPU, memory-transfer and OS-specific mechanisms behind explicit ABIs |
| Game application | Consuming game | Roster, levels, combat rules, save schema, authored assets, game-specific UI and balance |
| Audio | VentuSample and external host providers | Audio generation/DSP, audio assets and device transport; HYR does not embed a mixer or DSP suite |

HYR does not acquire devices, open files, create windows, start processes, access the network or grant capabilities. A Reaper policy record is not a device permission. The DAK kernel does not load game-engine code.

HYR may transport typed presentation or cue intent. Audio rendering, DSP, codec decoding and audio-device access remain outside HYR.

## 3. Engine architecture

The full design is organized into six cooperating layers:

1. **Platform/HAL contracts** — monotonic time, input events, surfaces, resource handles, worker scheduling and memory providers. The engine consumes explicit callbacks; it does not own OS handles.
2. **Core runtime/world** — bounded entity storage, generation-qualified identity, transforms, scene hierarchy, typed events, fixed-point math and state serialization.
3. **Simulation/physics** — fixed-step motion, broadphase/narrowphase collision, 2D/2.5D/3D geometry, character controllers and deterministic state updates.
4. **Rendering** — API-neutral render intent for sprites/tilemaps, 2.5D depth/parallax and 3D mesh/PBR paths; render graph, visibility, ordering, batching, lighting and post-processing.
5. **Camera/animation/presentation** — orthographic, rail/perspective and free 3D cameras; sprite/skeletal animation, blend graphs, frame events, HUD/SDF text and visual effects.
6. **Tools/replay/network contracts** — scene/debug inspectors, hot reload, profiling, headless tests, replay, rollback and state-sync contracts.

### Shared coordinate and mode model

- **2D:** orthographic projection; gameplay/collision in XY; Z can represent draw order.
- **2.5D:** deterministic 2D gameplay plane with perspective camera, depth layers, 3D scenery, lights and shadows.
- **3D:** 3D transforms, colliders, spatial queries, navigation, cameras, lighting and PBR materials.
- **Common presentation:** UI, SDF typography, world-space indicators and camera effects use shared versioned contracts.

The authoritative simulation must not depend on render FPS. Interpolation, camera shake, post-processing and visual effects never feed back into deterministic gameplay state.

## 4. Current native implementation

The standalone C17 target is built from hyr/ and does not require Python or a graphics SDK.

| Capability | Current implementation |
|---|---|
| World storage | Fixed-capacity HyrWorld; 128 generation-qualified entity slots; caller-owned storage |
| Simulation | Q16.16 transforms/velocity, integer elapsed-time accumulator, fixed tick bounded to 1–1000 Hz, bounded catch-up and overflow preflight |
| Original 2D collision | Layer-masked AABB candidate-pair query; does not yet resolve contact forces |
| CPU renderer | Caller-owned ARGB8888 rectangle-color surface, camera offset/zoom, clipping, stable layer order and alpha blend |
| State digest | Canonical field-by-field FNV-1a fingerprint; replay-divergence diagnostic, not cryptographic authentication |
| Matrix math | Row-major Q16.16 4×4 multiply and homogeneous point transform with checked overflow |
| Scene graph | Fixed-capacity 128-node hierarchy, generation-safe handles, parent validation, cycle rejection and transactional world-matrix evaluation |
| Projection | Fixed-point orthographic and perspective projection matrix constructors |
| 3D narrow phase | AABB intersection and minimum-translation contact selection; deterministic axis tie-break; not an impulse/rigid-body solver |
| Animation clock | Tick-based once/loop/ping-pong clip timeline with frame-event delivery; bounded calls and atomic insufficient-buffer behavior |

### Public native API

- hyr/include/hyr/hyr.h — world, entity, fixed-step, AABB candidate query and CPU renderer.
- hyr/include/hyr/hyr_scene.h — HyrVec3, HyrMat4, projection helpers and scene graph ABI.
- hyr/include/hyr/hyr_collision.h — 3D AABB validation, intersection and contact ABI.
- hyr/include/hyr/hyr_animation.h — deterministic clip/player/event ABI.
- hyr/src/hyr.c and hyr/src/render.c — original world/simulation/reference rendering.
- hyr/src/scene.c — matrix, projection and scene hierarchy implementation.
- hyr/src/collision.c — bounded AABB narrow-phase contact selection.
- hyr/src/animation.c — deterministic animation timeline and atomic event output.
- hyr/tests/test_hyr.c and hyr/tests/test_hyr_systems.c — original and extended regression suites.
- hyr/CMakeLists.txt — standalone CMake/CTest build with strict warnings and optional ASan/UBSan.

The scene graph and animation player use caller-owned fixed-capacity storage. Evaluation and event delivery are transactional where the API reports capacity or arithmetic failure.

## 5. Reaper integration

Reaper supplies the language-facing contracts and validation layer around HYR:

- stdlib/hope_you_rise.rpr — vector/matrix, camera/projection, viewport/AABB, render packet and frame admission.
- stdlib/hope_you_rise_pipeline.rpr — render-facing SoA projection, pipeline lifecycle descriptors, package/chunk manifests and bounded stream request ordering.
- stdlib/hope_you_rise_delivery.rpr — target, feature-pack, package-budget and replay/delivery descriptors.
- applications/hope_you_rise/ — versioned application/policy composition.
- docs/HOPE_YOU_RISE_TECHNOLOGY_ROADMAP_V1.md — native-provider, asset, rendering, replay and delivery phases.

Reaper modules validate semantics and describe intent. They do not compile GPU shaders, read/decompress assets, perform DMA, open devices, submit GPU work or create host processes. Combat policies and fighter-presentation packs are optional game-facing extensions; they do not define the HYR engine identity.

## 6. DAK host integration

DAK provides the unprivileged host boundary: session authority, ordered input, monotonic time, surface acquisition, presentation, release and failure/restart lifecycle.

Exactly one authoritative mutable world is allowed per session:

- **HYR-owned world:** DAK hosts one mutable HYR world through the bounded engine adapter.
- **External-world presentation:** the consuming game/DAK owns simulation; HYR consumes a generation-bound read-only snapshot for render/presentation.

Do not run two mutable worlds as competing authorities for the same match. The application declares the selected mode in its integration manifest.

The DAK adapter is a user-space library boundary. Real capability/session providers, controller input, native window/surface providers, Mora launch and package delivery each require their own implementation and target evidence.

## 7. Potreby as a separate consumer

Potreby is a separate 2D fighting game. Its C17 runtime owns fighter state, hit confirmation, damage, rounds and replay. Potreby may consume HYR presentation, but it must not instantiate a second mutable HYR combat world for the same match.

The target bridge uses a versioned, generation-bound snapshot containing current move/state, facing, movement, frame index and hitstop. HYR presentation must not mutate the game state. The DAK integration audit records the earlier Potreby animation bridge as deferred until its public animation/render API and CMake target references are reconciled; it is not marked complete here.

Potreby roster, move data, arenas, balance and campaign remain game-owned. The engine's 2.5D/3D roadmap does not imply that Potreby is a 3D game.

## 8. Roadmap 0 → 100

The original hybrid-engine blueprint is preserved as a staged plan. Phase numbers are roadmap labels, not completion percentages.

| Stage | Capability group | Main deliverables |
|---|---|---|
| 0–10 | Foundation | Platform contracts, timers/fixed-step loop, bounded allocators, math and job-system interface |
| 11–20 | World/ECS | Dense components, hierarchy/transforms, resource handles, scene/prefab serialization and events |
| 21–30 | Input | Keyboard/mouse/controller adapters, action maps, remapping, input buffer and SOCD |
| 31–40 | Rendering | Render graph, sprite batching/atlases/tilemaps, 2.5D depth/parallax, 3D PBR and post-processing |
| 41–50 | Cameras | Orthographic/rail/perspective rigs, group framing, state-driven camera and 3D collision |
| 51–60 | Physics | Spatial broadphase, 2D/3D shapes, character controller, contact solver and environment physics |
| 61–70 | Animation/gameplay contracts | Sprite/skeletal animation, blend graphs, IK, frame data and deterministic gameplay events |
| 71–80 | AI/navigation | A*/NavMesh, Utility AI/behavior trees, memory and fair reaction timing |
| 81–90 | Presentation | SDF/vector UI, localization, accessible layouts and world-space indicators |
| 91–100 | Tools/delivery | Editor/debugger, replay/rewind, rollback/state sync, headless tests and cross-platform packaging |

### Advanced target profiles

- WebGPU is a portable target, not a universal device assumption. Native Vulkan, Direct3D 12 and Metal providers require separate qualification.
- KTX2/Basis and glTF/meshopt are portable asset profiles; device format selection must use capability evidence.
- Gaussian splats and neural post-processing are optional feature packs with explicit fallbacks.
- Hot reload is transactional and retains the last known-good resource/pipeline until replacement validation completes.
- Procedural content pins seeds and rule versions.
- Replay stores authoritative inputs/ticks/seeds/checkpoints; nondeterministic visuals are not authoritative state.

## 9. Explicit non-claims

The current implementation is not a complete production 2D/2.5D/3D engine. These capabilities remain future work unless separate implementation and test evidence exists:

- Full 3D rigid-body response solver, joints, constraints and character controller.
- GPU provider, Render Graph execution, shader compilation, swapchains and presentation feedback.
- Texture/mesh decoding, package I/O, decompression, streaming, residency and hot reload.
- Full animation graph, skeletal deformation, IK, navigation, particles and authored camera rigs.
- Scene serialization, production editor and profiler UI.
- Audio mixer, DSP, codecs and device streams.
- Real controller/HID, window and device providers.
- Durable replay recorder/player, network transport, rollback and server authority.
- Release packaging and declared-hardware performance qualification.

A schema, mock provider, roadmap row or policy test never promotes a capability to implemented.

## 10. Build and verification

Standalone build and test:

    cmake -S hyr -B build/hyr -DBUILD_TESTING=ON -DHYR_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
    cmake --build build/hyr --parallel
    ctest --test-dir build/hyr --output-on-failure

The focused native workflow applies strict warnings as errors and AddressSanitizer/UndefinedBehaviorSanitizer on Ubuntu. Tests include stale handles, hierarchy cycles, transform overflow, projection math, no-partial scene publication, 3D contact selection, animation loop modes and atomic event-buffer failure.

## 11. Completion rule

A capability is complete only when its native implementation, public ABI, resource/lifecycle contract, positive/negative tests, CI result, failure behavior and target evidence agree. HYR reaches 100 only when a logical scene runs through qualified 2D, 2.5D and 3D paths on declared targets, with reproducible simulation/replay and measured performance.
