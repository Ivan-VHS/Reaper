# HYR — HopeYouRise Engine v2

HYR is a standalone, embeddable C17 2D game-runtime library. It can be hosted by Reaper, DAK or another application. HYR is a user-space library: it does not own the process, operating-system privileges, input devices, windows or presentation surfaces.

## Runtime core

- Caller-owned, fixed-capacity world storage; no heap allocation in the simulation, texture registry or software renderer.
- World-scoped, generation-checked entity and texture handles. Stale and cross-world handles fail closed.
- Q16.16 fixed-step movement with a bounded accumulator, a per-frame step budget and all-or-nothing frame commit on tick failure.
- Layer-masked AABB collision-pair reporting with explicit output-capacity reporting. This is a candidate query, not a contact solver.
- Deterministic ARGB8888 software renderer with camera offset, zoom, clipping, stable layer order, nearest-neighbour texture sampling, tint modulation and source-over alpha blending.
- Borrowed, immutable texture registration with generation-safe release. Textures are owned and freed by the host; a texture cannot be unregistered while an entity still references it.
- Bounded BMP importer for uncompressed 24-bit and 32-bit `BI_RGB` images, including bottom-up and top-down rows. Decoding writes to a caller-provided ARGB8888 buffer.
- Canonical field-by-field FNV-1a state hash. The v2 hash includes registered texture content identity and sprite source rectangles without hashing pointers, struct padding or host-endian byte layouts.

The engine is native C17. Reaper owns game rules and declarative policy. DAK or another platform host owns file I/O, input, window/surface lifecycle, audio devices, GPU resources, process/session rights and final presentation.

## Build and test

Build HYR independently:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Build it from the Reaper repository root:

```sh
cmake -S . -B build/reaper -DREAPER_BUILD_TESTS=ON
cmake --build build/reaper --parallel
ctest --test-dir build/reaper --output-on-failure
```

The public API is `hyr/include/hyr/hyr.h`. The standalone CTest target is `hyr-core`.

## BMP-to-sprite workflow

The host reads a BMP file into memory and allocates an ARGB8888 output buffer. HYR decodes the bytes, registers the resulting pixels as a borrowed texture, and assigns a source rectangle to an entity:

```c
/* bmp_bytes is host-read data; argb_pixels is host-owned storage. */
HyrImageInfo image;
HyrTextureHandle texture;
HyrStatus status = hyr_bmp_decode_argb8888(
    bmp_bytes, bmp_size, argb_pixels, argb_capacity, &image);
if (status != HYR_OK) {
    /* Handle malformed files or insufficient output capacity. */
}

status = hyr_texture_register_argb8888(
    &world, argb_pixels, image.required_bytes,
    image.width, image.height, image.pitch_pixels, &texture);
if (status != HYR_OK) {
    /* Keep ownership of argb_pixels in the host. */
}

status = hyr_sprite_texture_set(
    &world, player, texture,
    0u, 0u, image.width, image.height,
    64, 64, 10, UINT32_C(0xffffffff));
```

The host must keep `argb_pixels` alive and unchanged until `hyr_texture_unregister` succeeds. Destroy or reassign every referencing sprite before unregistering. After successful unregister, the host may free the pixel buffer. The host is responsible for synchronizing asset lifetime with rendering; HYR does not create threads or retain a lock on external memory.

The importer supports a BMP file header with a DIB header of at least 40 bytes, one plane, BI_RGB compression and 24- or 32-bit pixels. For 32-bit BI_RGB, the reserved alpha byte is ignored and decoded pixels are opaque. Row padding and top-down images are handled. RLE, bitfields, indexed/paletted BMP, PNG, JPEG, WebP, GIF, TGA, DDS and KTX are not decoded here. For those formats, use a vetted host decoder and register its ARGB8888 result with `hyr_texture_register_argb8888`.

## Runtime contracts

- Fixed simulation time is authoritative; rendering cadence does not change tick progression.
- Entity and texture handles include world identity, slot and generation.
- Collision output order is stable by entity slot.
- Sprite draws are stable by layer; equal-layer sprites retain entity-slot order.
- Texture pixel buffers are borrowed, immutable and host-owned.
- `hyr_render` validates all referenced textures before clearing or modifying the destination surface.
- `hyr_advance` applies a requested frame atomically: overflow in a later fixed tick does not leave earlier ticks partially committed.
- The state hash is a deterministic divergence diagnostic, not an authentication signature or anti-cheat proof.

## Boundaries and remaining work

HYR v2 is an embeddable 2D runtime core, not a finished all-in-one commercial engine. It does not yet provide a rigid-body contact/response solver, broad-phase spatial index, PNG/JPEG/WebP/GIF decoder suite, GPU backend, audio mixer, scene/save serializer, editor, built-in input/window backend, network transport, deterministic rollback, scripting sandbox or packaged game launcher. These belong in independently qualified subsystems or host adapters; they are not represented as implemented merely because their descriptors or Reaper policy contracts exist.

The public `HyrWorld` / `HyrSprite` layouts and canonical state-hash schema changed in v2. Recompile consumers against the v2 header. Do not treat raw `HyrWorld` memory as a persistent save format.
