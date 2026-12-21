> Historical v2 specification. The current implementation and API are documented in [HYR Engine v3](HYR_ENGINE_V3.md). The v2 capability claims below are retained as an immutable design snapshot.

# HYR Engine v2 — Native runtime and texture pipeline

**Product:** HopeYouRise  
**Engine:** HYR  
**Language:** ISO C17  
**Library:** `hyr/`  
**Contract family:** `hyr.* / v2`  
**Status:** native C17 runtime and bounded BMP-to-software-sprite path implemented; host platform services and advanced engine systems remain separate work.

## Ownership model

| Responsibility | Owner | Current contract |
|---|---|---|
| World storage, entity lifecycle, fixed ticks, AABB candidate pairs, deterministic software rasterization | HYR | `hyr/include/hyr/hyr.h` |
| Combat decisions, attack/cancel windows, motion selection and game-specific policy | Reaper | `applications/hope_you_rise/*.rpr` and native policy libraries |
| File reading, broad image-codec support, allocation/free, asset persistence, input, audio devices, windows, GPU resources, presentation and host permissions | DAK or another trusted host | Host adapter responsibility; not implemented by the core library |

HYR is a user-space library. It does not open devices, create processes, perform file or network I/O, call GPU APIs or acquire operating-system privileges.

## v2 implementation

### World and simulation

- Fixed-capacity entity storage and caller-owned `HyrWorld` memory.
- World-scoped entity handles with slot generations.
- Q16.16 movement at a configured tick rate.
- Bounded elapsed-time admission and fixed-step budget.
- Atomic `hyr_advance`: the world and output report are committed only after every tick requested by that call succeeds.
- Layer/mask-filtered AABB candidate-pair enumeration with an explicit required-count result.
- Canonical state hash schema v2. It serializes logical fields in a fixed byte order and includes texture content identity and sprite source rectangles.

### Texture registry

`hyr_texture_register_argb8888` registers a host-owned ARGB8888 image using a generation-qualified `HyrTextureHandle`. The registry stores a borrowed pointer, dimensions, pitch, byte capacity and a content hash. It does not copy or free pixel data.

The host must observe these lifetime rules:

1. Pixel storage remains allocated and immutable until unregister succeeds.
2. A texture referenced by any live sprite cannot be unregistered (`HYR_BUSY`).
3. Reassign or destroy all referencing sprites first.
4. Unregister the handle; only then release the pixel buffer.
5. Do not mutate a registered pixel buffer. The cached hash is an identity snapshot and is not recomputed on every frame.

Entity and texture handles reject stale generations and cross-world references. A freed slot increments its generation before reuse.

### BMP decoder

`hyr_bmp_decode_argb8888` accepts a byte buffer and writes decoded pixels into caller-provided memory. The function performs no file I/O and no allocation. It supports:

- `BM` file header and DIB header size 40 bytes or greater;
- one image plane;
- uncompressed `BI_RGB`;
- 24-bit BGR and 32-bit BGRX pixels;
- padded scanlines;
- bottom-up and top-down row order;
- configured dimension and pixel-count bounds.

The 32-bit BI_RGB reserved alpha channel is treated as opaque. Compressed BMP, `BI_BITFIELDS`, indexed/paletted images and other image formats are rejected. On success, `HyrImageInfo` reports width, height, packed output pitch and required byte count. The host must allocate output memory before calling the decoder.

### Textured software rendering

`hyr_sprite_texture_set` binds a texture source rectangle to a live entity and defines output dimensions, draw layer and ARGB tint. The existing `hyr_render` API draws both solid-color sprites and textured sprites into a caller-supplied ARGB8888 surface.

The v2 software renderer provides:

- stable ascending layer order (stable entity-slot order for ties);
- camera offset and zoom;
- nearest-neighbour sampling for deterministic pixel-art output;
- clipping against the target surface;
- ARGB tint modulation;
- straight-alpha source-over blending;
- validation of texture generations and source rectangles before the destination buffer is modified.

The renderer is a CPU fallback and reference implementation. It does not allocate render resources or provide a GPU backend.

## Minimal integration sequence

```text
Host reads BMP bytes
      |
      v
hyr_bmp_decode_argb8888(bytes, host_buffer)
      |
      v
hyr_texture_register_argb8888(world, host_buffer)
      |
      v
hyr_sprite_texture_set(world, entity, texture, source_rect, destination)
      |
      v
hyr_advance(world, elapsed_ns, max_steps)
      |
      v
hyr_render(world, host_surface, camera, clear_color)
      |
      v
Host presents its surface
      |
      v
Host detaches sprites -> unregisters texture -> frees pixels
```

All storage and OS interactions shown on the host side remain the host's responsibility. The host must ensure texture memory is not freed or changed while a frame can read it.

## Build and verification

Standalone build:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

Root build integration:

```sh
cmake -S . -B build/reaper -DREAPER_BUILD_TESTS=ON
cmake --build build/reaper --parallel
ctest --test-dir build/reaper --output-on-failure
```

The `hyr-core` test covers fixed-step/replay determinism, all-or-nothing overflow, entity generation checks, AABB query capacity, solid rendering, 24-bit bottom-up/top-down BMP decode, 32-bit BI_RGB alpha handling, malformed/truncated BMP input, texture registry lifetime, stale texture generations, textured sprite sampling and alpha blending.

## Compatibility

v2 extends the public `HyrWorld` and `HyrSprite` layouts and adds `HYR_BUSY`. Consumers must rebuild against the v2 header. The canonical state-hash schema is now version 2 and produces different hashes from v1. Raw `HyrWorld` struct dumps have never been a supported save format and must not be persisted as one.

## Capability maturity

| Capability | v2 status |
|---|---|
| Entity lifecycle and fixed-step simulation | Implemented |
| Deterministic state hash | Implemented; divergence evidence only |
| AABB pair query | Implemented; no contact/response solver |
| Solid sprite software renderer | Implemented |
| Texture registration and textured software sprites | Implemented |
| BMP BI_RGB 24/32-bit decode to ARGB8888 | Implemented |
| Full-format image import / asset filesystem / asset pack | Not implemented; host owns I/O and other codecs |
| Broad-phase spatial index / rigid-body solver | Not implemented |
| Native GPU renderer | Not implemented |
| Audio mixer and spatial audio | Not implemented |
| Scene serialization and save-game format | Not implemented |
| Built-in input, window and platform-present adapters | Not implemented |
| Editor, scripting sandbox and content pipeline UI | Not implemented |
| Network transport and rollback netcode | Not implemented |

The version is qualified only for the native library and test cases listed above. It is not described as a complete 3D or commercial engine, and no unbuilt platform binary is implied.
