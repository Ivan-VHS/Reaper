# HYR — HopeYouRise Engine v3

HYR (HopeYouRise Engine) is a standalone, embeddable C17 runtime library for deterministic simulation, scene transforms, collision queries, audio mixing and renderer-neutral presentation. It builds independently from the Reaper language toolchain and can be hosted by Reaper, Duck or another application without granting the engine operating-system privileges.

- generation-qualified world entities and texture handles;
- Q16.16 fixed-step simulation with an all-or-nothing catch-up frame;
- AABB candidate pair queries and a bounded sequential AABB contact solver;
- texture registration over borrowed immutable ARGB8888 buffers;
- BMP BI_RGB 24/32-bit import to ARGB8888;
- one renderer-neutral, stable-layer HyrDrawCommand list;
- deterministic CPU reference rendering for solid/textured sprites;
- canonical field-by-field world hash schema v3;
- caller-owned scene serialization, an edit-command/undo model, snapshot rollback ring and per-player input timeline;
- fixed-capacity float32 voice engine with a bounded command queue, sample-rate conversion, gain ramps, bus controls and realtime-safe rendering;
- generation-checked 3D scene graph with fixed-point matrix transforms, orthographic/perspective projections and all-or-nothing world-transform evaluation;
- 3D AABB contact queries with deterministic minimum-penetration-axis selection;
- optional SDL2 host adapter and optional JPEG/PNG/WebP decoder targets.

- Caller-owned fixed-capacity world storage; no heap allocation in the core.
- World-scoped, generation-checked entity handles; stale and cross-world handles fail closed.
- Q16.16 fixed-step movement with a bounded accumulator and per-frame step budget.
- Layer-masked AABB collision-pair reporting with explicit output-capacity reporting.
- Deterministic ARGB8888 software rectangle renderer with camera transform, zoom, clipping, stable layer order and source-over alpha blending.
- Native 2D/3D rendering extension with 12 2D and 13 3D algorithms. See [Render Plus v1](docs/RENDER_PLUS_V1.md) for the API, numeric contracts and limitations.
- Canonical field-by-field FNV-1a state hash. The hash does not read struct padding and serializes integers in a fixed byte order, so identical logical states produce identical replay evidence on supported C implementations.
- Bounded Carmack-era technique pack in `hyr/techniques.h`: dirty-tile invalidation, fixed-point 2.5D grid ray casting, front-to-back BSP traversal, visplane span merging, PVS bitsets, generation-aware LRU surface/page cache, triangle scan conversion, cubic Bezier tessellation, validated material-pass descriptors, Q16.16 square-root/reciprocal-square-root and trigonometric LUT, 2D software light accumulation, asset-descriptor admission and frame-budget evidence.
- Offline execution policy: network prediction/transport/server discovery and VR timewarp/stereo are not built into the runtime. Self-modifying code is explicitly disabled. GPU stencil shadow volumes remain a future qualified backend capability.

The engine library itself is native C17. Reaper's `.rpr` modules define application/game policy and validation. Duck or another host owns platform services; the engine is not a kernel module.

## Build HYR on its own

```sh
cmake -S hyr -B build/hyr -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --config Release --parallel
ctest --test-dir build/hyr -C Release --output-on-failure --no-tests=error
cmake --install build/hyr --prefix build/hyr-install
~~~

The same library is available as a subdirectory of the Reaper build. The core APIs are in `hyr/include/hyr/hyr.h`, `hyr/include/hyr/hyr_scene.h`, `hyr/include/hyr/hyr_collision.h`, `hyr/include/hyr/audio.h` and `hyr/include/hyr/hyr_render_plus.h`. The compatibility header `hyr/hyr_audio.h` forwards to the canonical float32 audio API. The standard build includes simulation, transforms, physics, collision, animation, rollback, scene serialization, texture registry and render-technique catalog. Optional integrations can be enabled with `-DHYR_BUILD_SDL_HOST=ON` (SDL2 required) and `-DHYR_BUILD_IMAGE_CODECS=ON` (JPEG, PNG, pkg-config and libwebp required).

## Ownership

**HYR owns:** world state, entity lifecycle, fixed ticks, engine-level collision queries and CPU software rendering primitives.

## Audio runtime

The canonical C17 audio module (`audio.h`) provides 64 fixed voice slots, 8 buses, a bounded single-producer command queue, fractional sample-rate conversion, looping/one-shot playback, pitch and pan, gain ramps, bus mute/solo, low-pass filtering, soft saturation, bit-depth reduction and sample-rate character profiles. `hyr_audio_render_f32` allocates no memory and takes no blocking locks. The optional SDL2 host adapter consumes this same float32 API; the retired duplicate PCM16 mixer declarations are no longer presented as an implemented backend. See the Audio Engine v1 document under `hyr/docs` for API and qualification limits.

## Current scope

HYR is a bounded engine foundation, not a complete commercial game or a drop-in engine with production GPU support. The standard renderer is a deterministic CPU reference renderer; the optional SDL2 adapter provides accelerated-window presentation when the host supplies a compatible SDL renderer, but this is not a Vulkan/Direct3D/Metal/WebGPU backend or a complete GPU resource pipeline. Image codecs are optional and require external libraries. The scene graph supplies transforms and hierarchy, not a visual scene editor. Physics remains a bounded fixed-step/AABB contact foundation rather than a full character controller, rigid-body solver or gameplay system. This repository does not yet contain a finished HopeYouRise game executable, authored levels/content, asset-streaming pipeline or complete game UX. Reaper's combat policy and trusted physics/contact provider remain separate.

## Determinism contract

- Simulation time advances only through fixed ticks.
- Integer Q16.16 values are authoritative; rendering cadence does not alter simulation time.
- Entity handles include world ID, slot and generation.
- Collision pair order is stable by entity slot.
- State hashing is canonical and excludes memory padding.
- Host input must be normalized, ordered and supplied for an identified simulation tick.

A hash is a divergence detector, not an authentication signature or anti-cheat proof.


## Agent runtime

The `hyr_ai` static library adds deterministic Behavior Trees, bounded GOAP planning, Utility AI selection, round-robin agent scheduling, four-way grid A* navigation and a guarded external LLM/RL proposal boundary. It reuses `HyrHandle` and caller-owned scratch memory; inference, Python, network clients and model weights remain outside the fixed-step runtime.

- Behavior graphs: maximum 64 nodes; cycles and invalid node arity are rejected.
- GOAP: maximum 32 actions and 256 explored states; positive costs and stable action IDs.
- Navigation: at most 4,096 cells with deterministic neighbour ordering.
- Scheduling: up to 128 generation-qualified agents per call.
- Model bridge: exact tick, actor generation and game-provided legal-action allowlist; rejected proposals use the declared deterministic fallback.

See [AI Agent Runtime v1](docs/AI_AGENT_RUNTIME_V1.md) and [Ecosystem Adapters v2](../../docs/HYR_ECOSYSTEM_ADAPTERS_V2.md). The AI runtime is a reusable decision substrate, not a built-in LLM or RL inference engine.
