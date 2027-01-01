# HopeYouRise (HYR) native engine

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

- Caller-owned fixed-capacity world storage; no heap allocation in the core.
- World-scoped, generation-checked entity handles; stale and cross-world handles fail closed.
- Q16.16 fixed-step movement with a bounded accumulator and per-frame step budget.
- Layer-masked AABB collision-pair reporting with explicit output-capacity reporting.
- Deterministic ARGB8888 software rectangle renderer with camera transform, zoom, clipping, stable layer order and source-over alpha blending.
- Native 2D/3D rendering extension with 12 2D and 13 3D algorithms. See [Render Plus v1](docs/RENDER_PLUS_V1.md) for the API, numeric contracts and limitations.
- Canonical field-by-field FNV-1a state hash. The hash does not read struct padding and serializes integers in a fixed byte order, so identical logical states produce identical replay evidence on supported C implementations.
- Bounded Carmack-era technique pack in `hyr/techniques.h`: dirty-tile invalidation, fixed-point 2.5D grid ray casting, front-to-back BSP traversal, visplane span merging, PVS bitsets, generation-aware LRU surface/page cache, triangle scan conversion, cubic Bezier tessellation, validated material-pass descriptors, Q16.16 square-root/reciprocal-square-root and trigonometric LUT, 2D software light accumulation, asset-descriptor admission and frame-budget evidence.
- Offline execution policy: network prediction/transport/server discovery and VR timewarp/stereo are not built into the runtime. Self-modifying code is explicitly disabled. GPU stencil shadow volumes remain a future qualified backend capability.

The engine library itself is native C17. Reaper's `.rpr` modules define application/game policy and validation. Duck is a trusted host and platform provider; the engine is not a kernel module.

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


The standalone target has no Python, graphics SDK or device-driver dependency. C17 sources use caller-owned storage in the bounded runtime paths.

## Public API

- `include/hyr/hyr.h` — fixed-capacity world, generation-safe entities, Q16.16 stepping, AABB candidate query and CPU ARGB8888 reference renderer.
- `include/hyr/hyr_scene.h` — Q16.16 4×4 matrices, point projection, orthographic/perspective projection and a generation-safe scene hierarchy.
- `include/hyr/hyr_collision.h` — validated 3D AABB intersection and deterministic minimum-translation contact evidence.
- `include/hyr/hyr_animation.h` — tick-based once/loop/ping-pong clip clock and frame-event delivery.

## Audio ownership

HYR contains no PCM mixer, DSP callback or audio-device provider. Reaper owns deterministic gameplay cue policy; VentuSample owns the `ventusample.game-audio/v1` PCM voice provider; DAK or another trusted host owns physical device lifecycle and callback submission. Audio is presentation-only and cannot mutate simulation state.

HYR does not contain an audio mixer, DSP suite, codec stack, filesystem loader, process launcher, network client or hardware device interface. Those responsibilities stay in the consuming game and its trusted host/providers.

HYR is a bounded game-runtime foundation, not a complete commercial game engine. The 3D path is a native CPU renderer and does not provide a qualified Vulkan/Direct3D/Metal/WebGPU backend, shader pipeline or GPU resource recovery. The optional SDL2 adapter supplies accelerated 2D presentation and a float32 audio device callback; the optional codec adapter decodes PNG/JPEG/WebP buffers. Full asset streaming, scene-editor UI, game-specific content and the complete release pipeline remain host/application deliverables. The AABB solver is deliberately limited and does not adjudicate combat; Reaper retains game/combat policy.

1. **HYR-owned world:** HYR owns the single mutable world for the session.
2. **External-world presentation:** a game remains authoritative and provides a generation-bound read-only snapshot to HYR.

Never run two mutable worlds as competing authorities for the same match. Potreby is a separate game and uses the external-world presentation mode; its combat runtime owns fighter state and match outcomes.

## CI

`.github/workflows/hyr-native.yml` builds the standalone C17 library with strict warnings-as-errors, ASan and UBSan, then executes both the core and extended system CTest suites.
