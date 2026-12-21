# HopeYouRise 2D Graphics Core v1

**Contract:** `reaper.hope-you-rise.graphics.v1`  
**Implementation:** `reaper/hope_you_rise.py`  
**Tests:** `tests/test_hope_you_rise.py`  
**Maturity:** deterministic CPU reference renderer; native GPU/window presentation remains a qualified host adapter.

## Ownership and integration

Reaper owns graphics math, fixed-point transforms, render-snapshot validation, layer ordering, software rasterization and the stable frame-buffer boundary. DAK owns the native game world and produces `DakGameRenderItem` records through `dak_game_world_build_render_snapshot`. `SpriteInstance.from_dak_render_item` and `HopeYouRiseRenderer.render_dak_snapshot` normalize those records without duplicating entity state.

A host adapter resolves opaque DAK asset IDs to immutable `Texture` values, passes the DAK snapshot into HopeYouRise, and forwards the resulting RGBA byte buffer to a native window or GPU presentation backend. Reaper does not open windows, load arbitrary files, create processes, access devices or submit GPU commands.

## Implemented behavior

- Q16.16 vector and affine-transform math, including deterministic integer CORDIC rotation.
- Translation, signed scaling, rotation, transform composition and inverse-transform sampling.
- Bounded ARGB8888 software surfaces, clipped rectangle fills, integer line rasterization and nearest-neighbor sprite sampling.
- Tinting, straight-alpha compositing, deterministic layer/entity ordering and stable RGBA export.
- DAK render-item normalization with world-generation consistency, duplicate-entity rejection, asset validation and explicit frame/texture budgets.
- SHA-256 framebuffer digest for reproducible fixture comparisons.

## Safety and numeric boundaries

Public integer fields reject booleans and out-of-range values. Q16.16 values use signed 32-bit storage. World generations and asset identities use nonzero unsigned 64-bit values. Surface dimensions are limited to 16,384 per axis and 16,777,216 total pixels; render snapshots are limited to 65,536 sprite commands. Lines are limited to 65,536 raster steps. These are explicit reference-backend admission limits, not claims about the theoretical capacity of every target GPU.

A singular transform, unknown asset, mixed world generation, duplicate entity or malformed DAK record fails closed. Texture memory is caller-owned and immutable from the renderer's perspective. The software backend does not perform network access, file loading, process execution or implicit host effects.

## Verification

Run:

```sh
python -m unittest tests.test_hope_you_rise -v
```

The tests cover CORDIC cardinal angles, affine round-trips, singular-transform rejection, clipping, alpha blending, sprite scale/rotation/tint, ordering, DAK snapshot normalization, invalid snapshots and framebuffer budgets.

Passing these tests qualifies the Python reference renderer only. A native GPU backend still needs its own ABI conformance, resource-lifetime, device-loss, synchronization, image-format, presentation and hardware evidence.
