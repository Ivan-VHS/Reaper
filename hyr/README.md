# HopeYouRise (HYR) native engine

HYR is a standalone, embeddable C17 game-runtime and software-rendering library. It is built independently from the Reaper language toolchain and can be hosted by Reaper, DAK or another application without granting the engine operating-system privileges.

## Build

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
cmake -S hyr -B build/hyr -DBUILD_TESTING=ON -DHYR_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

The standalone target has no Python, graphics SDK or device-driver dependency. C17 sources use caller-owned storage in the bounded runtime paths.

## Public API

- `include/hyr/hyr.h` — fixed-capacity world, generation-safe entities, Q16.16 stepping, AABB candidate query and CPU ARGB8888 reference renderer.
- `include/hyr/hyr_scene.h` — Q16.16 4×4 matrices, point projection, orthographic/perspective projection and a generation-safe scene hierarchy.
- `include/hyr/hyr_collision.h` — validated 3D AABB intersection and deterministic minimum-translation contact evidence.
- `include/hyr/hyr_animation.h` — tick-based once/loop/ping-pong clip clock and frame-event delivery.

## Current limitations

The AABB contact module does not solve impulses, friction, constraints or rigid-body response. The animation module is a sprite/clip timeline, not a skeletal blend graph or IK system. The renderer is a CPU rectangle-color fallback, not a GPU pipeline or texture decoder. The scene graph currently composes affine matrices supplied by the caller; TRS decomposition, quaternion editing, serialization and editor tooling are separate work.

HYR does not contain an audio mixer, DSP suite, codec stack, filesystem loader, process launcher, network client or hardware device interface. Those responsibilities stay in the consuming game and its trusted host/providers.

## Integration modes

1. **HYR-owned world:** HYR owns the single mutable world for the session.
2. **External-world presentation:** a game remains authoritative and provides a generation-bound read-only snapshot to HYR.

Never run two mutable worlds as competing authorities for the same match. Potreby is a separate game and uses the external-world presentation mode; its combat runtime owns fighter state and match outcomes.

## CI

`.github/workflows/hyr-native.yml` builds the standalone C17 library with strict warnings-as-errors, ASan and UBSan, then executes both the core and extended system CTest suites.
