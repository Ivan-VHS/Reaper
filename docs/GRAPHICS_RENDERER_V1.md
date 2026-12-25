# Reaper Graphics Renderer v1

Language contract: frameworks/graphics_renderer.rpr  
Native implementation: src/graphics_renderer.c  
Public API: include/reaper/graphics_renderer.h  
Native conformance: tests/test_graphics_renderer.c  
Reaper-language conformance: tests/graphics_renderer_conformance.rpr

## Purpose

Graphics Minimums and System Graphics Minimums define semantic component trees. This renderer closes the next boundary: it consumes vector geometry and paints and writes actual pixels into caller-owned image surfaces. It is a portable C17 CPU renderer, not a competing window toolkit, scene authoring language or GPU driver.

## Implemented v1

- RGBA8 and BGRA8 premultiplied-alpha surfaces.
- Rectangles, rounded rectangles, ellipses, lines and general paths.
- Line, quadratic Bézier and cubic Bézier path segments.
- Non-zero and even-odd fill rules.
- 4×4 subpixel coverage sampling for vector fills and strokes.
- Solid, linear-gradient and radial-gradient paints with pad, repeat and reflect spread.
- Source-over, multiply and screen compositing.
- Affine transforms, a bounded save/restore stack and device-pixel scissor clipping.
- Nearest-neighbor and bilinear image sampling from already-decoded caller-owned surfaces.
- A8 glyph-mask compositing for glyph runs positioned by a host text-shaping provider.
- Explicit caller-owned edge, intersection and coverage scratch memory. The renderer does not allocate heap memory.

Stroke geometry uses round caps and round joins. Stroke width is expressed in device pixels. Gradient stop channels and solid colors are normalized to the range 0–1. Image surfaces and render targets use premultiplied alpha.

## Ownership and integration boundary

Reaper owns the stable graphics-renderer contract and its portable C17 implementation. A native application host owns:

- window creation, swap chains, presentation and platform event delivery;
- font discovery, shaping, fallback, bidirectional layout and glyph rasterization;
- image decoding and asset lifetime;
- GPU device/driver access and any accelerated backend;
- higher-level scene scheduling, accessibility publication and native command dispatch.

The glyph-mask API is the explicit hand-off from a shaping provider. It does not pretend that font shaping is implemented inside the rasterizer. The renderer is a native host API today; this increment does not claim that Reaper source programs can invoke arbitrary native functions through a completed FFI.

## Resource contract

The caller supplies:
- a valid pixel surface with stride_bytes multiplied by height bytes;
- edge and intersection arrays large enough for the flattened path;
- a coverage row at least as wide as the surface.

The renderer validates dimensions, formats, strides, byte counts, path operations, paint stops and scratch capacities before drawing. Path curves are flattened into bounded line segments, with a v1 maximum of 96 segments per curve operation. A path that exceeds supplied scratch capacity is rejected rather than silently truncated. Immutable image and glyph-mask input buffers must not overlap the render-target storage; overlapping ranges are rejected before drawing.

## Current limitations

This is a useful raster foundation, not yet a full Skia/Direct2D-class production engine. V1 does not provide:
- GPU rendering, shader compilation, ray tracing or hardware presentation;
- SVG/CSS/HTML parsing or a browser layout engine;
- font shaping, font loading or outline-font ingestion;
- blur, backdrop filters, drop shadows, masks, blend trees or retained display-list caching;
- dashed strokes, miter/bevel joins, pattern paints or mesh gradients;
- ICC color management, HDR surfaces or wide-gamut output.

Those capabilities should be introduced as independently testable renderer layers and platform adapters, not hidden inside the language grammar or represented as completed by a scene descriptor.

## Verification

Native C test target: reaper-graphics-renderer-tests.

Reaper contract test:

    python -m unittest tests.test_graphics_renderer -v

Native test coverage includes surface validation, vector fills, quadratic/cubic paths, even-odd holes, gradients, transforms, clipping, round strokes, opacity, blend modes, image sampling and glyph masks.
