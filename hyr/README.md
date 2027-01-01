# HYR — HopeYouRise Engine v4

HYR is a standalone, embeddable C17 2D game-runtime foundation. It provides deterministic simulation and presentation primitives while keeping operating-system services, game policy, creative audio production and device ownership outside the engine.

## Implemented engine capabilities

- caller-owned bounded world storage and generation-qualified entity handles;
- deterministic Q16.16 fixed-step simulation with an explicit per-frame catch-up budget;
- AABB collision queries and bounded contact solving;
- generation-qualified texture handles and borrowed immutable ARGB8888 texture buffers;
- BMP texture import and a renderer-neutral draw-command list;
- deterministic CPU reference rendering and reusable 2D/3D math and drawing helpers;
- scene graph composition, animation clips, scene serialization and editor undo/redo;
- snapshot rollback, per-player input timelines and deterministic state hashing;
- optional SDL2 window/input/presentation adapter;
- optional PNG, JPEG and WebP decode adapter, enabled only when those libraries are available.

The core has no ambient filesystem, network, process, audio-device or privileged operating-system access. Scene storage and primary simulation buffers are caller-owned and bounded.

## Ownership boundaries

- **HYR:** world state, deterministic simulation, physics, scene/animation data and renderer-neutral presentation.
- **Reaper:** gameplay/combat policy, input-to-action rules, deterministic sound-cue intent and product orchestration.
- **VentuSample:** all audio production, synthesis, editing, effects, mixing, analysis, mastering and PCM asset export.
- **DAK:** physical device discovery, negotiated stream lifecycle, callback scheduling and platform output. The DAK HopeYouRise PCM-output host consumes immutable assets produced by VentuSample; it does not synthesize, mix, resample or apply DSP.

HYR deliberately does not ship an audio mixer, DSP runtime, device callback or sound-file decoder. Sound remains a presentation side effect and never changes combat state, simulation ticks or deterministic replay.

## Build

Standalone core:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Optional SDL2 presentation/input host:

```sh
cmake -S hyr -B build/hyr-sdl -DHYR_ENABLE_SDL2_HOST=ON -DBUILD_TESTING=ON
```

Optional image codecs (requires libpng, libjpeg and libwebp development packages):

```sh
cmake -S hyr -B build/hyr-codecs -DHYR_ENABLE_IMAGE_CODECS=ON -DBUILD_TESTING=ON
```

Sanitizers can be enabled with `-DHYR_ENABLE_SANITIZERS=ON` on supported GCC/Clang builds.

## Release boundary

This repository contains a tested engine foundation, not a finished shipped game. A polished game executable still requires authored production art/animation, packaged assets and resource residency, a qualified accelerated renderer, completed frontend/session flows and target-device verification. Online PvP and privileged kernel execution are not part of the offline engine contract.
