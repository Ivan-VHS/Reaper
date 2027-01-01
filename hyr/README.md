# HYR — HopeYouRise Engine v3

HYR is a standalone, embeddable C17 game-runtime and software-rendering library. It is built independently from the Reaper language toolchain and can be hosted by Reaper, DAK or another application without granting the engine operating-system privileges.

- generation-qualified world entities and texture handles;
- Q16.16 fixed-step simulation with an all-or-nothing catch-up frame;
- AABB candidate pair queries and a bounded sequential AABB contact solver;
- texture registration over borrowed immutable ARGB8888 buffers;
- BMP BI_RGB 24/32-bit import to ARGB8888;
- one renderer-neutral, stable-layer HyrDrawCommand list;
- deterministic CPU reference rendering for solid/textured sprites;
- canonical field-by-field world hash schema v3;
- caller-owned scene serialization, an edit-command/undo model, snapshot rollback ring and per-player input timeline;
- fixed-capacity PCM16 voice mixer.

- Caller-owned fixed-capacity world storage; no heap allocation in the core.
- World-scoped, generation-checked entity handles; stale and cross-world handles fail closed.
- Q16.16 fixed-step movement with a bounded accumulator and per-frame step budget.
- Layer-masked AABB collision-pair reporting with explicit output-capacity reporting.
- Deterministic ARGB8888 software rectangle renderer with camera transform, zoom, clipping, stable layer order and source-over alpha blending.
- Native 2D/3D rendering extension with 12 2D and 13 3D algorithms. See [Render Plus v1](docs/RENDER_PLUS_V1.md) for the API, numeric contracts and limitations.
- Canonical field-by-field FNV-1a state hash. The hash does not read struct padding and serializes integers in a fixed byte order, so identical logical states produce identical replay evidence on supported C implementations.
- Bounded Carmack-era technique pack in `hyr/techniques.h`: dirty-tile invalidation, fixed-point 2.5D grid ray casting, front-to-back BSP traversal, visplane span merging, PVS bitsets, generation-aware LRU surface/page cache, triangle scan conversion, cubic Bezier tessellation, validated material-pass descriptors, Q16.16 square-root/reciprocal-square-root and trigonometric LUT, 2D software light accumulation, asset-descriptor admission and frame-budget evidence.
- Offline execution policy: network prediction/transport/server discovery and VR timewarp/stereo are not built into the runtime. Self-modifying code is explicitly disabled. GPU stencil shadow volumes remain a future qualified backend capability.

The engine library itself is native C17. Reaper's `.rpr` modules define application/game policy and validation. DAK is a host and platform provider; the engine is not a kernel module.

## Build HYR on its own

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Optional platform and image providers can be enabled independently:

```sh
cmake -S hyr -B build/hyr-host -DBUILD_TESTING=ON \
  -DHYR_ENABLE_SDL2_HOST=ON -DHYR_ENABLE_IMAGE_CODECS=ON
cmake --build build/hyr-host --parallel
ctest --test-dir build/hyr-host --output-on-failure
```


The same library is available as a subdirectory of the Reaper build. The public APIs are in `hyr/include/hyr/hyr.h` and `hyr/include/hyr/hyr_render_plus.h`.

## Ownership

**HYR owns:** world state, entity lifecycle, fixed ticks, engine-level collision queries and CPU software rendering primitives.

## Audio runtime

The C17 audio module provides 64 fixed voice slots, 8 buses, fractional sample-rate conversion, looping/one-shot playback, pitch and pan, gain ramps, bus mute/solo, low-pass filtering, soft saturation, bit-depth reduction and sample-rate character profiles. The callback allocates no memory and takes no blocking locks. See the Audio Engine v1 document under hyr/docs for the API, tests and qualification limits.

## Current scope

HYR is a bounded foundation, not a complete commercial engine. The new 3D path is a native CPU renderer and does not provide a Vulkan/Direct3D/Metal/WebGPU backend, window or swapchain presentation, texture decoding, asset streaming, a scene editor or a complete game pipeline. Collision detection reports candidate pairs; it does not move bodies or adjudicate combat. Reaper's combat policy and trusted physics/contact provider remain separate.

## Determinism contract

- Simulation time advances only through fixed ticks.
- Integer Q16.16 values are authoritative; rendering cadence does not alter simulation time.
- Entity handles include world ID, slot and generation.
- Collision pair order is stable by entity slot.
- State hashing is canonical and excludes memory padding.
- Host input must be normalized, ordered and supplied for an identified simulation tick.

A hash is a divergence detector, not an authentication signature or anti-cheat proof.
