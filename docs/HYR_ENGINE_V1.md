# HopeYouRise (HYR) Engine v1 — canonical identity and architecture

**Project:** HopeYouRise (HYR)  
**Product type:** general-purpose game engine  
**Implementation anchor:** standalone C17 runtime in hyr/  
**Policy language:** Reaper  
**Host/platform integration:** DAK user space  
**Status:** foundational engine implementation; the wider 2D / 2.5D / 3D blueprint remains a staged roadmap.

## 1. Canonical identity

**HYR is only a game engine. It is not a standalone game and it does not own a game's roster, characters, moves, arenas, campaign, story, or game-specific balance.**

Games built with HYR own their own domain data and gameplay. HYR supplies reusable world/runtime, simulation, rendering, presentation, and tooling capabilities. Potreby is one consuming game project, not a component or product mode of HYR.

The engine's direction is one shared architecture for 2D, 2.5D, and 3D. Projection, camera, physics, and render paths are selected capabilities over common runtime contracts; they are not three unrelated engines.

## 2. Ownership and integration boundaries

| Area | Canonical owner | Responsibility |
|---|---|---|
| Engine world/runtime | HYR C17 library | Bounded world storage, entity identity, fixed-step advancement, collision candidate queries, software reference rendering, canonical state digest |
| Language and game policy | Reaper | Reusable Reaper contracts, gameplay policy, scene/pipeline descriptors, command validation, conformance tests |
| Native host | DAK user space | Session lifecycle, capability checks, clock/input providers, window/surface ownership, presentation callbacks, package/launch integration |
| Hardware mechanisms | DAK platform services / qualified native providers | Actual device, GPU, memory-transfer, and OS-specific mechanisms behind explicit ABIs |
| Game application | The consuming game | Roster, levels, combat rules, save schema, authored assets, game-specific UI and balance |
| Audio authoring and DSP | VentuSample | Audio generation, DSP authoring, analysis, and versioned audio assets |

The HYR runtime does not acquire devices, open files, create windows, start processes, access the network, or grant itself capabilities. A Reaper policy record is not a device permission. The DAK kernel does not load game-engine code.

HYR may emit typed event or cue intent, but it does not contain a second audio mixer, DSP suite, codec stack, or audio-device backend.

## 3. Engine architecture

The full design is organized into six cooperating layers:

1. **Platform boundary and HAL contracts** — monotonic time, input events, surfaces, file/resource handles, worker scheduling and memory providers. The engine consumes explicit host callbacks; it does not own OS handles.
2. **Core runtime and world data** — fixed-capacity storage, generation-qualified entity handles, transforms, scene hierarchy, component storage, typed event queues, fixed-point math and state serialization.
3. **Simulation and physics** — fixed-step motion, broadphase and narrowphase collision, 2D/2.5D/3D geometry, character controllers, hit/hurt/push volumes and deterministic game-state updates.
4. **Rendering** — one render-intent model with 2D sprites/tilemaps, 2.5D depth/parallax and 3D mesh/PBR paths; render graph, visibility, ordering, batching, lighting and post-processing.
5. **Camera, animation and presentation** — orthographic, rail/perspective and free 3D cameras; camera rigs; sprite and skeletal animation; blend graphs; frame events; HUD/SDF text and presentation effects.
6. **Tools, replay and networking contracts** — scene/debug inspectors, hitbox and navigation overlays, hot reload, profiling, deterministic headless tests, replay, rollback and state-sync contracts.

Audio playback is intentionally not a seventh HYR subsystem. Game events may describe cues, but audio rendering and DSP stay outside the engine.

### Shared coordinate and mode model

- **2D:** orthographic projection; gameplay and collision in the XY plane; Z is available for draw ordering.
- **2.5D:** gameplay can remain on a deterministic 2D plane while a perspective camera, depth layers, 3D scenery, lighting and shadows provide visual depth.
- **3D:** full 3D transforms, colliders, spatial queries, navigation, cameras, lighting and PBR materials.
- **Common presentation:** UI, SDF typography, world-space indicators and camera effects consume the same versioned render/presentation contracts.

The authoritative simulation must not depend on render FPS. Interpolation, camera shake, color grading and visual effects must not feed back into deterministic gameplay state.

## 4. Current executable foundation

The current hyr/ directory is a real, independently buildable C17 static library, but it is a foundation rather than the complete 0–100 engine.

| Capability | Current evidence / boundary |
|---|---|
| Build | hyr/CMakeLists.txt, static target hyr, standalone CMake/CTest project |
| World storage | Fixed-capacity HyrWorld; HYR_MAX_ENTITIES = 128; no heap allocation in the core world path |
| Entity identity | World-scoped handles with slot generations; stale handles are rejected |
| Simulation | Q16.16 coordinates, integer elapsed-time accumulator, fixed tick rate bounded to 1–1000 Hz, bounded catch-up |
| Motion | Transform and velocity integration with retained fractional remainders and overflow preflight |
| Collision | Layer-masked AABB candidate-pair reporting in stable slot order; **not** a contact-response or rigid-body solver |
| Software renderer | Caller-owned ARGB8888 surface; rectangle-color sprites, camera offset/zoom, clipping, stable layer ordering and alpha blending |
| State digest | Field-by-field FNV-1a logical-state hash; useful for replay divergence checks, **not** cryptographic authentication |
| Resource ownership | Caller-owned world and destination surface; no implicit filesystem, decoder, GPU or device access |

Public API and implementation anchors:

- hyr/include/hyr/hyr.h — public C ABI, world/entity/transform/velocity/body/sprite types and API.
- hyr/src/hyr.c — world lifecycle, generation checks, Q16.16 fixed-step motion, AABB candidate query and state hash.
- hyr/src/render.c — bounded ARGB8888 CPU reference renderer.
- hyr/tests/test_hyr.c — focused native engine regression suite.
- hyr/CMakeLists.txt — independent build and test target.

The current renderer is a CPU rectangle/sprite-color fallback, not a GPU renderer or a complete texture/mesh pipeline. AABB query results identify candidate pairs; they do not resolve impulses, friction, constraints or rigid-body response.

## 5. Reaper integration

Reaper supplies the language-facing contracts and validation layer around HYR. Confirmed source areas include:

- stdlib/hope_you_rise.rpr — vector/matrix, camera/projection, viewport/AABB, render packet and frame-admission contracts.
- stdlib/hope_you_rise_pipeline.rpr — render-facing SoA projection, pipeline lifecycle descriptors, package/chunk manifests, bounded stream request ordering, Gaussian-splat metadata and optional local neural-pass policy.
- stdlib/hope_you_rise_delivery.rpr — target, feature-pack, package-budget and replay/delivery descriptors.
- applications/hope_you_rise/ — versioned application/policy composition and integration examples.
- docs/HOPE_YOU_RISE_TECHNOLOGY_ROADMAP_V1.md — provider, asset, rendering, replay and delivery strategy.

These Reaper modules validate semantics and describe intent. They do not compile GPU shaders, read or decompress assets, perform DMA, open a device, run neural inference, submit GPU work, or create a host process.

Combat policy and fighter presentation may be supplied as optional game-facing policy packs. They are not the identity of HYR and do not make the engine a fighting game. A consuming game remains authoritative for its own game-specific state.

## 6. DAK host integration

DAK provides the unprivileged host boundary around the engine: session authority, ordered input, monotonic time, surface acquisition, presentation, release and failure/restart lifecycle.

There are two valid runtime modes, and they must not be mixed within one session:

- **HYR-owned world mode:** DAK hosts one mutable HYR world through the bounded engine adapter.
- **External-world presentation mode:** a game or DAK-owned simulation remains authoritative; HYR consumes a generation-bound, read-only snapshot for rendering/presentation.

Never run two mutable ECS/world instances as competing authorities for the same match. The application chooses one owner and records it in its integration manifest.

The DAK adapter is a user-space library boundary. Real DAK capability/session providers, input devices, native window/surface provider, Mora launch registration and package delivery require separate implementation and target verification. A tested adapter seam is not evidence of a complete interactive OS desktop.

## 7. Potreby integration profile

Potreby is a separate 2D fighting game that consumes HYR presentation capabilities. Its own C17 match/combat runtime remains the authority for fighter state, hit confirmation, damage, rounds and replay. HYR must not create a second mutable combat world for a Potreby match.

The intended presentation flow is:

1. Potreby commits its authoritative 60 Hz match step.
2. A versioned, generation-safe match snapshot exposes the fighter's current move/state, facing, movement, frame index and hitstop status.
3. The HYR/Reaper presentation adapter maps that snapshot to a bounded motion/clip description.
4. The host decodes approved source atlases into caller-owned pixel buffers and composes the HYR software output with the game arena/HUD.
5. Visual timing freezes during hitstop without changing authoritative combat timing.

Potreby-specific roster, move data, arena definitions, balance and campaign content remain in Potreby. The 2.5D/3D engine roadmap does not imply Potreby is already a 3D game.

## 8. Roadmap 0 → 100

The original hybrid-engine blueprint is preserved as a staged capability plan. The percentages are phase labels, not current completion percentages.

| Stage | Capability group | Main deliverables |
|---|---|---|
| 0–10 | Foundation | Platform contracts, timer/fixed-step loop, bounded allocators, vector/matrix and deterministic math, job-system interface |
| 11–20 | World and ECS | Dense component storage, hierarchy/transforms, resource handles, scene/prefab serialization, typed events |
| 21–30 | Input | Keyboard/mouse/controller adapters, action mapping, remapping, 4–8 frame buffer, motion/SOCD parsing, optional haptics |
| 31–40 | Rendering | Render graph, sprite batching/atlases/tilemaps, 2.5D depth/parallax, 3D PBR and post-processing |
| 41–50 | Cameras | Orthographic/rail/perspective rigs, group framing, state-driven camera, collision-aware 3D camera |
| 51–60 | Physics | Spatial broadphase, 2D/3D primitives, character controller, hit/hurt/push volumes, environment physics |
| 61–70 | Animation and gameplay contracts | Sprite/skeletal animation, blend graphs, IK, startup/active/recovery frame data, deterministic contact/gameplay events |
| 71–80 | AI and navigation | A*/NavMesh, bounded Utility AI + behavior trees, short-term memory and fair reaction timing |
| 81–90 | Presentation | SDF/vector UI, localization, accessible layouts, world-space semantic indicators and presentation feedback |
| 91–100 | Production tools and delivery | Editor/debugger, replay/rewind, rollback/state sync, headless simulation, cross-platform packaging and performance gates |

### Advanced rendering and asset targets

- WebGPU is a portable target profile, not an assumption of universal device support; native Vulkan, Direct3D 12 and Metal providers require separate qualification.
- KTX2/Basis and glTF/meshopt are candidate portable asset profiles. Device format selection must be capability-driven.
- Gaussian splats and neural post-processing are optional feature packs with explicit fallbacks. They must never become dependencies of small 2D games.
- Hot reload is transactional: keep the last known-good scene, resource and pipeline active until the replacement is validated and safe to publish.
- Procedural content is reproducible only when seed, rules and version are pinned.
- Replay records authoritative inputs, ticks, seeds and versioned state checkpoints; nondeterministic visual output is not authoritative state.

## 9. Explicit non-claims

The current implementation must not be described as providing a complete 2D/2.5D/3D engine. The following remain future work unless a separate implementation and evidence say otherwise:

- 3D world/physics solver, scene hierarchy and broadphase/narrowphase beyond current AABB candidate reporting;
- GPU providers, Render Graph execution, shader compilation, swapchains and real presentation feedback;
- texture/mesh decoding, package I/O, decompression, streaming, residency and hot reload;
- full animation graphs, skeletal deformation, IK, navigation and particle simulation;
- scene serialization, production editor, profiler UI and asset authoring tools;
- audio mixer, DSP, codecs and device streams;
- real controller/HID, window and device providers;
- replay recorder/player, online transport, rollback and server authority;
- production packaging and declared-hardware performance qualification.

A schema, mock provider, roadmap row or policy test does not promote a feature to implemented.

## 10. Build and verification

Standalone engine check:

    cmake -S hyr -B build/hyr -DBUILD_TESTING=ON
    cmake --build build/hyr --parallel
    ctest --test-dir build/hyr --output-on-failure

The engine should also be tested with strict compiler warnings, sanitizers, invalid/stale handles, capacity boundaries, overflow preflight, undersized output buffers, repeatable state hashes and clean-room builds.

## 11. Completion rule

A capability is complete only when its native implementation, public ABI, resource/lifecycle contract, positive and negative tests, CI result, failure behavior and target evidence agree. The full engine reaches 100 only when one logical scene can run through qualified 2D, 2.5D and 3D paths on declared targets, with reproducible simulation/replay and measured performance. Until then, report each feature by its actual maturity state.
