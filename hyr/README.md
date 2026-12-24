# HYR — HopeYouRise Engine

HYR is a standalone, embeddable C17 2D game-runtime library. It is built independently from the Reaper language toolchain and can be hosted by Reaper, Duck or another application without granting the engine operating-system privileges.

## Runtime core

- Caller-owned fixed-capacity world storage; no heap allocation in the core.
- World-scoped, generation-checked entity handles; stale and cross-world handles fail closed.
- Q16.16 fixed-step movement with a bounded accumulator and per-frame step budget.
- Layer-masked AABB collision-pair reporting with explicit output-capacity reporting.
- Deterministic ARGB8888 software rectangle renderer with camera transform, zoom, clipping, stable layer order and source-over alpha blending.
- Canonical field-by-field FNV-1a state hash. The hash does not read struct padding and serializes integers in a fixed byte order, so identical logical states produce identical replay evidence on supported C implementations.
- Bounded Carmack-era technique pack in `hyr/techniques.h`: dirty-tile invalidation, fixed-point 2.5D grid ray casting, front-to-back BSP traversal, visplane span merging, PVS bitsets, generation-aware LRU surface/page cache, triangle scan conversion, cubic Bezier tessellation, validated material-pass descriptors, Q16.16 square-root/reciprocal-square-root and trigonometric LUT, 2D software light accumulation, asset-descriptor admission and frame-budget evidence.
- Offline execution policy: network prediction/transport/server discovery and VR timewarp/stereo are not built into the runtime. Self-modifying code is explicitly disabled. GPU stencil shadow volumes remain a future qualified backend capability.

The engine library itself is native C17. Reaper's `.rpr` modules define application/game policy and validation. Duck is a host and platform provider; the engine is not a kernel module.

## Build HYR on its own

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

The same library is available as a subdirectory of the Reaper build. Its public API is in `hyr/include/hyr/hyr.h`.

## Integration boundary

**HYR owns:** world state, entity lifecycle, fixed ticks, engine-level collision queries and software fallback rendering.

**Reaper owns:** game rules, move profiles, AI decision policy, application composition, script-level contracts and editor/debugger tooling.

**Duck owns:** host process/session lifecycle, input-device acquisition, window/surface ownership, presentation, resource capabilities, packaging and recovery. Duck consumes HYR as an unprivileged user-space library; the kernel does not load game code.

## Deliberate limits

The current runtime is a bounded foundation, not a complete commercial engine. It does not yet include a general rigid-body solver, broad-phase spatial index, GPU renderer, texture decoder, audio mixer, asset pipeline, scene serializer, editor, network transport or rollback implementation. Collision detection reports candidate pairs; it does not move bodies or adjudicate combat. Reaper's combat policy and a trusted physics/contact provider remain separate.

## Determinism contract

- Simulation time advances only through fixed ticks.
- Integer Q16.16 values are authoritative; rendering cadence does not alter simulation time.
- Entity handles include world ID, slot and generation.
- Collision pair order is stable by entity slot.
- State hashing is canonical and excludes memory padding.
- Host input must be normalized, ordered and supplied for an identified simulation tick.

A hash is a divergence detector, not an authentication signature or anti-cheat proof.
