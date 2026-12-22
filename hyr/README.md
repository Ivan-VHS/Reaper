# HYR — HopeYouRise Engine v3

HYR is the canonical, embeddable C17 2D runtime in this repository. This release extends the existing world/entity/texture/sprite implementation; it does not create parallel versions of those systems. Reaper owns declarative game/combat policy. DAK or another trusted host owns file I/O, device permissions, authenticated networking and process lifecycle.

The current capability map and explicit non-goals are in ../docs/HYR_ENGINE_V3.md.

## Core runtime

The required target is a bounded C17 library with caller-owned state:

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

## Rendering

hyr_build_draw_list is the single canonical implementation of renderable filtering, world-to-screen transform, scale, texture-generation validation, source-rectangle validation and stable layer ordering.

Two backends execute the same list:

- hyr_render — deterministic CPU reference renderer with nearest-neighbour texture sampling, tint, alpha blending and surface clipping.
- Optional hyr-sdl — SDL2 accelerated 2D presenter with texture uploads, resizable host window, keyboard/mouse/wheel/quit input and presentation.

The SDL2 backend requires SDL to report its accelerated renderer flag. It fails closed instead of pretending that software fallback is GPU acceleration. It also discovers up to four SDL game controllers and exposes their buttons/axes. The interactive scene viewport supports click selection, move via arrows/WASD/gamepad, a selection outline and Ctrl+Z/Ctrl+Y. It is not a direct Vulkan/D3D12/Metal implementation, a 3D mesh pipeline or a GPU compute API.

## Physics

Use hyr_rigidbody_set to mark an entity static, dynamic or kinematic. hyr_physics_solve applies bounded AABB contact impulses, restitution, friction and positional correction. hyr_physics_advance runs it after each fixed simulation tick.

This is a useful 2D AABB solver, not a full general rigid-body package: no rotated polygons, angular motion, joints, continuous collision detection, broad-phase spatial index or 3D simulation yet.

## Audio

hyr_audio_mixer_init/play/stop/voice_set_mix/mix_i16 implement up to 32 generation-safe voices over borrowed immutable PCM16 mono/stereo samples. The mixer provides fixed-point sample-rate conversion, linear interpolation, looping, volume, panning and saturating stereo accumulation.

Optional hyr-sdl can route its callback to an SDL2 stereo PCM16 output device. The host must keep clip memory alive and use hyr_sdl_audio_lock/unlock around voice changes while the callback is running.

The current mixer does not include spatial audio/HRTF, an effects graph, MIDI, streaming decoders, recording or DAW-grade routing.

## Image import

- The core BMP importer accepts uncompressed BI_RGB 24-bit and 32-bit BMP, top-down or bottom-up.
- Optional hyr-codecs uses libpng, libjpeg and libwebp for PNG/JPEG/WebP in-memory decode to caller-owned straight-alpha RGBA8.
- Neither importer performs file I/O, owns memory or downloads assets. The host reads files, allocates storage and converts RGBA8 to the ARGB8888 texture-registry layout when using the current HYR texture API.

The optional codec target is omitted at configure time when the required development libraries are not present.

## Scenes, editing, save/load

hyr_scene_editor exposes generation-safe selection and a bounded 64-command transform undo/redo model. The optional SDL2 host adds a viewport interaction layer (select, move, selection outline, undo/redo). It is not a complete standalone editor executable with outliner, inspector, asset/material browser or prefab tools.

hyr_scene_save/load use an explicit versioned little-endian scene representation and CRC32 corruption check. Texture content identities are saved instead of process pointers; matching textures must be registered before loading. CRC32 is not cryptographic authentication. Raw HyrWorld memory is never a persistent save format.

## Rollback/network foundation

hyr_rollback_buffer stores caller-owned world snapshots; hyr_input_timeline stores bounded, sequence-checked per-player input frames in tick/player order. Hosts must retain texture and audio memory referenced by retained snapshots/voices.

These are local rollback and deterministic-input primitives. HYR also provides a versioned little-endian input-frame packet encoder/decoder with session ID, packet sequence, bounded payload size and CRC32 corruption detection. They do not provide sockets, encryption, peer identity, cryptographic packet authentication, NAT traversal, jitter management, packet replay protection state or a complete online match coordinator. The host/network adapter authenticates peers and submits validated frames; Reaper game policy consumes them.

## Build the standalone engine

Core-only build (optional dependencies disabled):

    cmake -S hyr -B build/hyr-core -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DHYR_ENABLE_SDL2_HOST=OFF -DHYR_ENABLE_IMAGE_CODECS=OFF
    cmake --build build/hyr-core --parallel
    ctest --test-dir build/hyr-core --output-on-failure

Build optional SDL2 and image codecs on Debian/Ubuntu:

    sudo apt-get install libsdl2-dev libpng-dev libjpeg-dev libwebp-dev pkg-config
    cmake -S hyr -B build/hyr-full -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DHYR_ENABLE_SDL2_HOST=ON -DHYR_ENABLE_IMAGE_CODECS=ON
    cmake --build build/hyr-full --parallel
    ctest --test-dir build/hyr-full --output-on-failure

Optional CMake targets:

| Target | Purpose |
|---|---|
| hyr | Required C17 core, CPU rendering, AABB physics, PCM mixer, scenes and rollback |
| hyr-sdl | SDL2 accelerated 2D renderer, window/event provider and audio device |
| hyr-codecs | PNG/JPEG/WebP to RGBA8 |

## Native regression tests

CTest registers:

- hyr-core — fixed ticks, handles, collision candidates, state hash and software rendering;
- hyr-texture-pipeline — BMP decode, texture lifetime, source rectangles and common draw-list ordering;
- hyr-services — physics impulses, static-body rules, PCM playback, scene round trip, CRC rejection, undo/redo, snapshots and input timeline;
- hyr-codecs — PNG/JPEG/WebP decode and output-capacity behavior when codec development libraries are available.

A source test is not evidence of a successful run. Check the GitHub Actions result for the exact branch commit before treating a build as release-qualified.
