# HYR — HopeYouRise Engine v3

HYR is a standalone, embeddable C17 game-runtime and software-rendering library. It is built independently from the Reaper language toolchain and can be hosted by Reaper, Duck or another application without granting the engine operating-system privileges.

## Native runtime

- generation-qualified world entities and texture handles;
- Q16.16 fixed-step simulation with an all-or-nothing catch-up frame;
- AABB candidate-pair queries and a bounded sequential AABB contact solver;
- texture registration over borrowed immutable ARGB8888 buffers;
- BMP BI_RGB 24/32-bit import to ARGB8888;
- one renderer-neutral, stable-layer HyrDrawCommand list;
- deterministic CPU reference rendering for solid/textured sprites;
- canonical field-by-field world hash schema v3;
- caller-owned scene serialization, edit-command/undo model, snapshot rollback ring and per-player input timeline;
- fixed-capacity PCM16 voice mixer, exposed as a separately selected audio API.

The full C17 source set is listed in hyr/CMakeLists.txt. The CMake graph keeps the two historical audio API families in separate libraries because their entry points overlap. Optional SDL2 host, PNG/JPEG/WebP codecs and Zig conformance are explicit opt-in targets.

## Reaper policy layer

The companion Reaper .rpr layer owns deterministic policy and validation rather than native world mutation. Fifteen bounded modules cover:

- world/entity command envelopes and generation handles;
- spatial broad phase, animation graph and rollback timeline;
- asset dependency validation, particles and render frame graphs;
- bounded utility AI and normalized input history;
- domain-derived deterministic RNG streams;
- Q16.16 affine transform hierarchy and weighted navigation;
- priority-ordered event bus and scene-chunk residency;
- PBR material descriptors and alpha-sort constraints.

The adapter is hyr/backend/hope_you_rise.rpr. The reference/VM regression pack is tests/hope_you_rise_runtime_v2.rpr; CI runs source check, reference engine and VM. See hyr/docs/REAPER_NATIVE_RUNTIME_V3.md.

## Build HYR on its own

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure

# Optional independent Zig 0.17.1 conformance
zig fmt --check hyr/zig/src/hyr.zig
zig test hyr/zig/src/hyr.zig
```

Enable optional providers only when their dependencies are installed:

```sh
cmake -S hyr -B build/hyr-full \
  -DBUILD_TESTING=ON \
  -DHYR_ENABLE_SDL2_HOST=ON \
  -DHYR_ENABLE_IMAGE_CODECS=ON \
  -DHYR_ENABLE_ZIG_CONFORMANCE=ON
```

## Ownership

**HYR owns:** world state, entity lifecycle, fixed ticks, engine-level collision/physics execution, scene serialization and CPU reference rendering.

**Reaper owns:** game-domain policy, input/AI proposals, event/asset/animation/frame-graph validation and deterministic command envelopes.

**Duck owns:** clock/input/window/surface/device providers and user-space OS integration.

**VentuSample owns:** audio assets, samples, offline DSP and creative audio work. Keep audio authoring and DSP outside the engine repository.

## Current scope

HYR is a bounded foundation, not a complete commercial engine. The 3D path includes CPU rendering and math foundations but does not provide a qualified production GPU backend, swapchain, full 3D physics/CCD, general asset streaming, online transport or a complete editor. Reaper frame-graph descriptors do not imply GPU device creation. Scene streaming and navigation modules define deterministic policy contracts; host I/O and path following remain explicit providers.

## Determinism contract

- Simulation time advances only through fixed ticks.
- Integer Q16.16 values are authoritative; rendering cadence does not alter simulation time.
- Entity handles include world ID, slot and generation.
- Collision pair order is stable by entity slot.
- State hashing is canonical and excludes memory padding.
- Host input is normalized, ordered and supplied for an identified simulation tick.
- Reaper policy results are revalidated by the native owner before mutation.

A state hash is a divergence detector, not an authentication signature or anti-cheat proof. A committed source file is not a verified runtime until its owning test suite passes on the cited commit.
