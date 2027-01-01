# HYR Engine v3 — shared render pipeline and native subsystem foundations

**Product:** HopeYouRise  
**Engine:** HYR  
**Language:** ISO C17  
**Current state hash schema:** v3  
**Runtime:** bounded 2D engine core  
**Status:** native simulation, bounded AABB physics, float32 real-time audio, scene serialization/editor model, snapshot/input rollback and bounded rendering extensions are implemented; SDL2 presentation/audio and PNG/JPEG/WebP decoding are optional host adapters that require system development libraries.

HYR extends the existing hyr/ runtime. It does not introduce a second world model, entity system, sprite renderer or game policy framework. Reaper remains the language/game-policy layer. The host remains responsible for operating-system services, file access, devices, networking, allocation and final application lifecycle.

## Ownership and non-duplication

| Responsibility | Canonical owner | Implementation |
|---|---|---|
| Entity/world storage, Q16.16 fixed ticks and deterministic state hash | HYR | hyr/src/hyr.c |
| Sprite/texture registration and shared render command generation | HYR | hyr/src/render.c, hyr/include/hyr/hyr.h |
| CPU reference rendering | HYR | hyr_render |
| Accelerated 2D presentation, window, keyboard/mouse events and audio-device callback | HYR SDL2 host adapter | hyr/src/sdl_host.c, optional hyr-sdl target |
| AABB contact impulses, restitution, friction and positional correction | HYR | hyr/src/physics.c |
| PCM voice playback/mix and resampling | HYR | hyr/src/audio.c |
| PNG/JPEG/WebP decoding to RGBA8 | HYR codec adapter over established system libraries | hyr/src/codecs.c, optional hyr-codecs target |
| Scene binary schema and transform undo/redo command model | HYR | hyr/src/scene.c |
| Snapshot ring and per-player ordered input timeline | HYR | hyr/src/rollback.c |
| Attack policy, animation/game policy and .rpr orchestration | Reaper | applications/hope_you_rise/, backend/game_*.rpr |
| File I/O, asset discovery/import UI, audio/GPU device ownership, sockets, authenticated networking and OS/window lifecycle policy | Duck or another trusted host | Platform adapter boundary |

### One render pipeline

hyr_build_draw_list is the single source of truth for renderable-entity validation, camera transform, scale, texture-generation checks, source rectangle validation and stable ascending layer order.

The CPU renderer and SDL2 accelerated presenter consume the same HyrDrawCommand records. Backend code only executes those commands; it does not define a second transform or sorting implementation. The draw-list API uses caller-owned storage and reports the required command count.

### Resource lifetime

- Entities and textures use world-scoped generation handles.
- Texture pixel memory remains borrowed, immutable and host-owned.
- SDL2 caches a backend texture by slot generation and the CPU-computed texture content identity.
- Hosts must not mutate or release a pixel buffer while HYR or a retained rollback snapshot can read it.
- The HyrAudioEngine borrows immutable float32 sample buffers; the host must keep clip data alive until the corresponding voice is inactive.
- Scene files store texture content identities, not pointers or device handles. Assets must be registered in the destination world before loading a scene which references them.

## Simulation and physics

The core preserves bounded caller-owned world storage and a Q16.16 fixed-step clock. hyr_advance remains the simulation integration primitive. It commits a host frame atomically: if a later catch-up tick fails, earlier staged ticks from that call do not leak into the live world.

Rigid bodies are configured through hyr_rigidbody_set:

- **Static:** zero inverse mass and no fixed-step integration.
- **Dynamic:** positive bounded inverse mass.
- **Kinematic:** zero inverse mass but externally supplied velocity still affects dynamic contacts.

hyr_physics_solve uses the existing layer/mask-filtered AABB candidate query and performs bounded sequential axis-aligned contact resolution. It supports restitution, friction and penetration correction. hyr_physics_advance runs the solver after every fixed tick in the requested host-frame budget and stages the whole operation before commit.

This is a real but deliberately limited 2D solver. It does not yet implement rotated polygons, circles/capsules, angular velocity, torque, joints, constraints, continuous collision detection, a broad-phase spatial index, sleeping islands or a full rigid-body integrator. Do not describe it as a general-purpose 3D physics engine.

## Shared rendering and SDL2 accelerated backend

The default CPU reference renderer remains available without external dependencies. It draws solid and textured ARGB8888 sprites with:

- stable layer order from the shared draw list;
- camera offset and zoom;
- nearest-neighbour source sampling;
- source rectangles and transform scaling;
- tint and straight-alpha source-over blending;
- surface clipping and preflight validation.

When SDL2 is available, the optional hyr-sdl target provides an accelerated SDL renderer. It requires the SDL renderer to report the accelerated flag and fails closed otherwise. It creates a resizable native host window, polls keyboard/mouse/wheel/quit input and up to four SDL game controllers (buttons and axes), uploads texture registry entries and presents the same HYR draw list through SDL textures and draw calls. It can open an SDL float32-stereo audio device and call the canonical HyrAudioEngine renderer from its callback.

This target is an accelerated 2D presentation backend. It is not a direct Vulkan, Direct3D 12 or Metal device/queue implementation; it does not provide 3D mesh pipelines, compute shaders, ray tracing, shader compilation, descriptor heaps, explicit GPU fences or GPU resource recovery. SDL2 selects its platform renderer implementation. The CPU renderer remains the deterministic reference path.

## Audio engine

The standalone `hyr_audio` target implements the canonical caller-owned `HyrAudioEngine` API in `hyr/include/hyr/audio.h` and `hyr/src/audio.c`. The old PCM16 `HyrAudioMixer` header was never backed by an implementation and is now a deprecated include shim; it does not advertise nonexistent symbols.

Supported API: `hyr_audio_init`, `hyr_audio_play`, `hyr_audio_stop`, `hyr_audio_voice_set`, `hyr_audio_bus_set`, `hyr_audio_profile_set`, `hyr_audio_render_f32` and `hyr_audio_stats_snapshot`.

Implemented behavior:

- up to 64 fixed-capacity voices and 8 gain/mute/solo buses;
- caller-owned interleaved float32 mono/stereo clip data;
- fractional Q32.32 sample-rate conversion, pitch, looping and one-shot playback;
- per-voice gain ramps, fade stops and stereo pan;
- bounded SPSC command queue with explicit queue-full reporting;
- master gain, low-pass filtering, soft saturation and bounded bit-depth/profile processing;
- F32 output and atomic render/voice/queue diagnostics;
- no heap allocation, device access, blocking locks or filesystem work in the render callback.

The SDL2 host opens a matching float32 stereo device and calls `hyr_audio_render_f32` from its callback. The engine's single-producer rule still applies: serialize control calls before submitting commands. Stop and close the device before destroying the engine or releasing borrowed clip storage. `hyr_sdl_audio_lock` / `hyr_sdl_audio_unlock` are available when the host must temporarily exclude callback execution during an engine-lifetime operation.

This is a bounded game-runtime audio engine, not a DAW. It does not provide spatial/HRTF rendering, a general plugin/effects graph, device-independent stream decoding, sample-bank filesystem, MIDI/sequencer, audio capture or platform-specific low-latency guarantees. Those remain explicit host/production deliverables.

## Image codecs and asset path

The optional hyr-codecs target uses libpng, libjpeg and libwebp to decode in-memory encoded bytes into caller-owned straight-alpha RGBA8. It checks dimension/pixel bounds, destination capacity and input/output overlap. The decoder does not open files or own either buffer.

The existing BMP importer still decodes uncompressed 24-bit and 32-bit BI_RGB data to ARGB8888. The texture registry also accepts already decoded ARGB8888 from any trusted host decoder.

The codec adapter deliberately uses established system libraries rather than embedding three independent codec implementations. The caller can use hyr_rgba8_to_argb8888 to convert decoded RGBA8 into the HYR texture registry's ARGB8888 layout, or pass RGBA8 directly to Reaper Sprite Forge.

Supported by the optional adapter: PNG, JPEG and WebP. Not included: GIF, AVIF, TIFF, TGA, DDS, KTX, video codecs, filesystem enumeration, archive mounting, asset signing or remote downloads.

## Scene editing and persistence

hyr_scene_editor is the native scene-editing command model. It supports generation-qualified selection and a bounded 64-command transform undo/redo history. It is suitable as the model layer beneath a graphical editor.

hyr_scene_save and hyr_scene_load use an explicit versioned little-endian binary representation. The file contains the fixed-tick state, entity columns, sprite descriptors, rigid-body values and texture content hashes. A CRC32 check detects accidental corruption. It is not cryptographic authentication.

Scene load stages and validates the entire incoming representation before replacing the live world. Texture references are remapped to matching content hashes already registered in the destination world. Missing assets fail closed.

The optional SDL2 host now includes an interactive scene viewport: click selects the topmost sprite, the selection outline/gizmo is shown in the accelerated view, arrow/WASD keys or the first connected controller move the selected transform, and Ctrl+Z/Ctrl+Y uses the same central undo/redo history. It is a practical viewport/editor interaction layer, not yet a complete authoring environment: there is no hierarchy/outliner, property inspector, resize/rotation gizmo, material/asset browser, animation editor, prefab system, plugin UI or dedicated editor executable.

## Rollback and network boundary

hyr_rollback_buffer is a caller-owned ring of up to 256 snapshots. It captures and restores exact tick states and can discard snapshots after a correction point. hyr_input_timeline stores a bounded, per-player sequence-checked input history ordered by tick and player. The versioned HYRNET1 packet encoder/decoder serializes up to 64 ordered frames with a session identifier, packet sequence, fixed little-endian fields and CRC32 validation. It rejects malformed ordering, wrong sessions, truncation and corrupted payloads before exposing frames.

These primitives are useful for local replay and a future rollback session coordinator. They do not implement a network transport. They do not encrypt or authenticate packets, establish sessions, handle NAT traversal, estimate jitter, predict missing input, negotiate versions, or automatically replay a game-specific command stream after restore. The host/network adapter must authenticate peers, enforce replay protection on packet sequence values, validate peer permissions and deliver decoded deterministic input frames to the timeline. CRC32 only detects accidental corruption; it is not authentication. Reaper game policy decides how those frames affect a match.

The state hash is a deterministic divergence diagnostic. It is not an anti-cheat proof, MAC, signature or remote trust mechanism.

## Build

Standalone core:

    cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
    cmake --build build/hyr --parallel
    ctest --test-dir build/hyr --output-on-failure

To build the optional SDL2 accelerated host and PNG/JPEG/WebP decoders on Debian/Ubuntu:

    sudo apt-get install libsdl2-dev libpng-dev libjpeg-dev libwebp-dev pkg-config
    cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DHYR_ENABLE_SDL2_HOST=ON -DHYR_ENABLE_IMAGE_CODECS=ON
    cmake --build build/hyr --parallel
    ctest --test-dir build/hyr --output-on-failure

Optional targets are created only when their development libraries are found:

- hyr — core, texture importer, shared render list, simulation, physics, PCM audio, scenes and rollback.
- hyr-sdl — SDL2 accelerated 2D presenter, window/event provider and audio output device.
- hyr-codecs — PNG/JPEG/WebP to RGBA8 codec adapter.

The integrated Reaper build configures the same targets through add_subdirectory(hyr). Its HYR CI job installs the optional libraries and builds/tests the optional targets as part of the integrated native gate.

## Verification status

The repository contains native tests for:

- fixed-step simulation, deterministic state hashes and atomic overflow;
- texture registry lifetime, BMP orientation and textured software rendering;
- shared draw-list geometry, stable order and capacity handling;
- AABB contact impulses, static-body integration and contact correction;
- PCM voice playback, mixing and generation-safe release;
- scene save/load round trips, CRC rejection and editor undo/redo;
- rollback snapshots, restoration, input ordering and stale sequence rejection;
- PNG/JPEG/WebP decode and capacity rejection.

Tests are source-level regression fixtures until they pass on the exact branch revision. A configured target or an authored test is not itself runtime evidence. The integrated CI run must be green before the branch is considered release-qualified.

## Compatibility

The public HyrWorld, HyrEntity and HyrSprite structures have been extended. The state hash schema is now v3 and differs from v1/v2. Consumers must rebuild against the current headers. Raw in-memory struct dumps are not a save format. Use hyr_scene_save / hyr_scene_load.
