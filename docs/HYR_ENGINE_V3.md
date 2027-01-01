# HYR Engine v3 — HopeYouRise game runtime

**Product:** HopeYouRise · **Engine:** HYR · **Language:** ISO C17  
**State hash schema:** v3 · **Runtime:** bounded 2D simulation and presentation foundation.

HYR builds on the existing `hyr/` runtime. It does not introduce a second world model, entity system, sprite renderer or game-policy framework. Reaper remains the application/game-policy layer. Duck owns operating-system services, device I/O, filesystem access, networking and final application lifecycle.

## Ownership

| Responsibility | Owner |
|---|---|
| Entity/world storage, Q16.16 fixed ticks, deterministic state hash | HYR |
| Sprite/texture registry and stable render-command generation | HYR |
| CPU reference rendering and shared draw-list validation | HYR |
| AABB physics, restitution, friction, penetration correction | HYR |
| Animation, scene graph, transform undo/redo model, rollback ring and input timeline | HYR |
| BMP import and optional PNG/JPEG/WebP decode adapter | HYR |
| Window, accelerated 2D presentation and keyboard/mouse/controller input | Optional SDL2 video-only host |
| Attack policy, Reaper orchestration and gameplay cue intents | Reaper |
| Audio authoring, rendering, processing and playback modules | VentuSample |
| Physical audio-device lifecycle and trusted host services | Duck |

HopeYouRise/HYR does not contain or package a mixer, DSP graph, PCM decoder, stream ring, sample-rate converter, audio callback or device I/O. The Reaper gameplay sound-cue policy is metadata and validation only. Audio failure never mutates deterministic simulation state.

## Shared render pipeline

`hyr_build_draw_list` is the single source of truth for renderable-entity validation, camera transform, scale, texture-generation checks, source-rectangle validation and stable ascending layer order. The CPU renderer and SDL2 presenter consume the same `HyrDrawCommand` records; backend code does not define a second transform or sorting implementation.

The render-list API uses caller-owned storage and reports the required command count. The CPU reference renderer supports solid and textured ARGB8888 sprites, camera offset/zoom, nearest-neighbour source sampling, source rectangles, scaling, tint, straight-alpha source-over blending, clipping and preflight validation.

## Resource lifetime and import

- Entities and textures use world-scoped generation handles.
- Texture pixel memory is borrowed, immutable and host-owned.
- SDL2 caches textures by slot generation and content identity.
- Scene files persist texture content identities, not pointers or device handles.
- BMP import supports uncompressed 24-bit and 32-bit BI_RGB.
- The optional codec adapter decodes PNG/JPEG/WebP in-memory data into caller-owned RGBA8; it does not open files or own buffers.
- Filesystem enumeration, archive mounting, asset signing, remote downloads and asset streaming remain host/product work.

The codec adapter uses established system libraries. It validates dimensions, pixel limits, input/output overlap and caller capacity before exposing decoded pixels.

## Simulation and physics

The core preserves bounded caller-owned world storage and a Q16.16 fixed-step clock. `hyr_advance` stages a host-frame update atomically: failed catch-up ticks do not partially leak into the live world.

Rigid bodies support static, dynamic and kinematic modes. `hyr_physics_solve` uses layer/mask-filtered AABB contacts with restitution, friction and positional correction. `hyr_physics_advance` runs the solver after each fixed tick and stages the complete operation before commit.

This is a bounded 2D solver, not a general-purpose physics engine. Rotated polygons, circles/capsules, angular velocity, torque, joints, constraints, continuous collision detection, spatial broad-phase indexing, sleeping islands and 3D physics are not implemented.

## Animation, scene model and rollback

The animation module provides bounded frame/clip state and deterministic tick-based advancement. The scene module owns versioned little-endian save/load and a generation-qualified selection/transform command model with bounded undo/redo. Scene loading stages and validates the full incoming representation before replacing a live world; texture hashes must resolve in the destination registry.

The rollback module provides a caller-owned snapshot ring of up to 256 states, per-player ordered input history and a bounded HYRNET1 packet codec. The packet includes session identity, sequence and CRC32. CRC detects accidental corruption; it is not authentication.

These are rollback/session primitives, not a complete multiplayer service. Authenticated transport, peer/session establishment, replay protection, NAT traversal, jitter estimation, missing-input prediction, protocol negotiation and automatic game-specific replay remain host/product work.

## Optional SDL2 video host

The optional `hyr_sdl_video` target creates a resizable native window, requires an accelerated SDL renderer, polls keyboard/mouse/wheel/quit events and up to four game controllers, uploads texture-registry entries and presents the shared HYR draw list.

It is strictly video/input. It opens no audio device and contains no audio callback or mixer API. It is not a direct Vulkan, Direct3D 12 or Metal backend; SDL chooses the platform renderer. There is no 3D mesh pipeline, compute shader, ray tracing, explicit GPU queue, descriptor heap or GPU resource recovery.

The viewport adapter is not a finished level editor: a hierarchy/outliner, property inspector, transform gizmos, asset/material browser, animation editor, prefab system and dedicated authoring executable remain future work.

## Build

Portable engine:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
cmake --install build/hyr
```

Optional SDL2 video and image codecs:

```sh
sudo apt-get install libsdl2-dev libpng-dev libjpeg-dev libwebp-dev
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DHYR_ENABLE_SDL2_VIDEO_HOST=ON -DHYR_ENABLE_IMAGE_CODECS=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Optional targets are opt-in:

- `hyr` — game simulation, physics, animation, texture import, render list, scene model and rollback.
- `hyr_sdl_video` — SDL2 accelerated 2D window/presentation/input host; no audio APIs.
- `hyr_codecs` — PNG/JPEG/WebP decoder adapter.

The integrated Reaper build uses the same targets through `add_subdirectory(hyr)`. A configured target or authored test is not runtime evidence; qualification requires CI to pass on the exact revision.

## Tests and release limits

Registered CTest coverage includes fixed-step simulation/state hashes, texture lifetime and BMP decoding, draw-list geometry/order/capacity, AABB physics, scene save/load and editor history, rollback snapshots/input ordering/network packet rejection, and optional codec decode/capacity rejection. The optional SDL2 target is compile-qualified in its dedicated CI job.

HYR is an engine foundation, not a completed commercial fighting game. Remaining gates include a game executable and content pipeline, complete menus/roster/stage/animation content, full skeletal animation, a production GPU backend beyond SDL's selected renderer, asset residency/streaming, complete editor UX, authenticated network session orchestration, accessibility/input remapping, crash diagnostics and platform performance qualification. Audio authoring/processing belongs to VentuSample; physical audio I/O belongs to Duck.

## Compatibility

The public `HyrWorld`, `HyrEntity` and `HyrSprite` structures have been extended. The state hash schema is v3 and differs from v1/v2; consumers must rebuild against current headers. Raw in-memory struct dumps are not a save format. Use `hyr_scene_save` / `hyr_scene_load`.
