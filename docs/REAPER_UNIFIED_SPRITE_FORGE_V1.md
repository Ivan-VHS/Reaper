# Reaper Unified Sprite Forge v1

**Contract:** `reaper.sprite-forge/v1`  
**Owner:** Reaper  
**Native implementation:** bounded C17 library  
**Policy surface:** `stdlib/game_sprite_forge.rpr`  
**Status:** first deterministic image-processing slice; host renderer/import integration remains a separate boundary

## Purpose

Sprite Forge gives a game project one repeatable operation for bringing different decoded images into a shared sprite presentation profile. A developer supplies one or more visual references, a batch of source images, and a target canvas. The forge derives one palette from the reference set and applies the same profile to every source.

The operation is deliberately deterministic. Equal pixel inputs, options and implementation version produce equal palette and output pixels. It does not depend on a network service, hidden global state or a random seed.

## What it does

- Analyze up to 32 reference images and extract up to 16 frequent colors using a fixed 3-3-2 RGB histogram.
- Normalize up to 128 source images per batch.
- Resize to one canvas, using centered `contain` or centered `cover` placement.
- Select nearest-neighbor filtering for pixel-art edges or bilinear filtering for smoother artwork.
- Blend each non-transparent output pixel toward the nearest color in the shared palette, with a strength from 0 to 1000 permille.
- Preserve source alpha. Bilinear sampling interpolates color in premultiplied-alpha space to reduce edge halos.
- Keep output transparent outside the fitted image.
- Validate the complete batch before writing the first output, so a bad descriptor or output size cannot leave a half-written batch.

The C interface consumes decoded, straight-alpha RGBA8 buffers. It does not own file I/O or general image-codec decoding. HYR Engine v2 contains a separate, deliberately narrow 24/32-bit uncompressed BMP importer that outputs ARGB8888; it is not a general-purpose decoder and does not change Sprite Forge's RGBA8 input contract. A host may use a vetted decoder for PNG, JPEG, WebP or other formats and adapt decoded pixels to the Forge contract.

## One-operation workflow

1. Choose one or more approved references that express the target palette and look.
2. Decode each source to RGBA8 in the host asset pipeline.
3. Submit the reference views, all source views and one `ReaperSpriteForgeOptions` value to `reaper_sprite_forge_batch()`.
4. Store each resulting RGBA buffer as an engine asset and assign the resulting asset ID through the existing `sprite.set` command.
5. Keep the generated profile with the asset manifest so later imports can reproduce the same style settings.

A typical target might be a 128×128 transparent canvas, `contain`, `bilinear`, and style strength 850. For crisp pixel art, choose `nearest`; use `cover` only when cropping to fill the canvas is acceptable.

## Reaper policy contract

`stdlib/game_sprite_forge.rpr` validates the declarative request:

- `[schema, reference_images, source_images, options]`
- image descriptor: `[source_key, width, height, stride_bytes, "rgba8"]`
- options: `[canvas_width, canvas_height, fit_mode, filter, style_strength_permille]`

It can also construct a validated `dak.game-engine-command.v1` `sprite.set` tuple after the host has registered an output as an engine asset. This preserves the existing command shape and does not invent a new renderer opcode.

The JSON-facing request equivalent is defined in `schemas/reaper.sprite-forge.v1.schema.json`.

## Limits and ownership

| Resource | Limit |
|---|---:|
| References per style analysis | 32 |
| Source images per batch | 128 |
| Canvas/source dimension | 4096 px per side |
| Canvas/source pixels | 16,777,216 per image |
| Palette entries | 16 |
| Analysis samples | 1,048,576 per reference set |

Reaper owns request semantics, validation and orchestration. The C17 module owns bounded palette analysis and pixel transformation. A platform asset host owns file decoding, texture upload, asset identity and memory lifetime. The DAK game runtime owns entity validation and actual sprite presentation.

## Explicit non-goals

This slice does **not** redraw objects, infer object meaning, generate animation frames or learn an artistic style from semantic content. Palette harmonization and geometric normalization can make unrelated assets feel more coherent, but cannot turn a photograph into a matching hand-painted character or guarantee a shared art direction by itself. That requires a separate model-driven generation or artist-authored transformation pipeline.

This commit also does not claim a built-in file importer, GPU renderer, sprite atlas packer, animation authoring UI or live game-runtime deployment. The repository's existing game command is declarative; host integration must be implemented and qualified independently.

## Verification

The native test target is `reaper-sprite-forge-tests`, registered with CTest as `native-sprite-forge-v1`. The Reaper policy test is `tests/test_sprite_forge_runtime.py` and exercises both the tree-walk and VM interpreters.

A test is complete only when it is run against this exact branch revision. Build and test results must be recorded separately from the existence of test source.
