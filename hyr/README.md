# HopeYouRise (HYR) native engine

HYR is a general-purpose C17 game engine. It is not a game. A consuming game owns its own characters, rules, levels, match state and authored assets.

## Build

From the repository root:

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
