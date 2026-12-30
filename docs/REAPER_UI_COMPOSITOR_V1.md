# Reaper Advanced UI Compositor v1

**Schema:** reaper.ui-compositor.v1  
**Native ABI:** C17, REAPER_UI_COMPOSITOR_ABI_V1 = 1  
**Library:** reaper_ui_compositor  
**Public API:** include/reaper/ui_compositor.h  
**Implementation:** src/ui_compositor.c  
**Native tests:** tests/test_ui_compositor.c  
**Reaper authoring contract:** frameworks/ui_compositor.rpr  
**Conformance fixture:** tests/ui_compositor_conformance.rpr

## Goal

Give Reaper applications a higher-fidelity paint/composition layer for deliberately designed interfaces: layered surfaces, editorial layouts, dashboards, desktop shells, custom controls, vector illustrations and complex branded application chrome.

This layer complements, rather than replaces, the retained scene and GUI-builder contracts. Reaper keeps ownership of application state and declarative intent. The compositor receives a bounded ordered list of paint commands and turns that list into a vector document. A host remains responsible for native windows, input, resources, display integration and any hardware renderer.

## What v1 implements

- Rectangles, rounded rectangles, ellipses, lines, image placements and vector paths.
- Move, line, quadratic Bézier, cubic Bézier and close path segments.
- Solid, linear-gradient and radial-gradient paints with ordered alpha-capable color stops.
- Independent stroke color/width and per-command opacity.
- Drop shadows with bounded offset, blur, spread and color.
- Rectangular clipping regions.
- Affine 2D transforms.
- Normal, multiply, screen, overlay, darken and lighten blend modes.
- Non-zero and even-odd path fill rules.
- Host-resolved image keys with contain, cover and stretch fit modes.
- Deterministic painter order and bounded SVG output for preview, interchange and regression tests.

The Reaper-native module builds and validates data-only descriptors. The C17 ABI validates the final host-facing commands again, so source descriptors cannot bypass native bounds or resource checks.

## Bounds and safety

The v1 ABI limits a scene to 8,192 paint commands, a path to 1,024 segments, and a gradient to 16 stops. Viewports are limited to 16,384 × 16,384 logical units. SVG output is caller-owned and capped at 64 MiB.

Numeric values must be finite and within declared ranges. Gradient stops must be ordered. Path operations and style enums are checked. Image keys are restricted to local relative forms (assets/... or ./...), limited to 255 bytes and checked against an ASCII allowlist; parent traversal, duplicate separators, drive prefixes and arbitrary URLs are rejected. The compositor does not open files, make network requests, create windows or submit GPU work.

## Minimal native use

A host creates a ReaperUiCompositorDesc with a versioned ABI, viewport, background and an ordered array of ReaperUiCompCommand values. Each command carries its own bounds, paint, stroke, optional shadow, optional transform and clip, blend mode, and path or image payload.

Call reaper_ui_compositor_validate() before accepting a scene. Then call reaper_ui_compositor_render_svg() with a caller-owned buffer. A too-small buffer, invalid command or unsafe image key returns a stable result code; no partial frame is reported as successful.

See the test fixture for a concrete composition using gradients, a Bézier path, a clipped surface, shadow, transform and blend mode.

## Build and verify

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper_ui_compositor reaper-ui-compositor-tests
ctest --test-dir build -R native-ui-compositor-v1-advanced-vector-paint --output-on-failure
python -m reaper tests/ui_compositor_conformance.rpr
```

The native regression test checks emitted SVG features, invalid geometry, opacity bounds, path/style validation, unsafe asset traversal and undersized output buffers.

## Maturity and explicit boundaries

**Implemented:** bounded C17 command ABI, input validation, SVG serialization, Reaper-side descriptor constructors/validation, CMake target, install rule and focused native tests.

**Not claimed in v1:**

- a Vulkan, Direct3D, Metal, OpenGL or native GPU renderer;
- native window/compositor adapters or presentation/frame scheduling;
- SVG input parsing, raster-image decoding, font loading, text shaping, rich typography or video/3D rendering;
- GPU shader compilation, texture upload, batching, render-graph scheduling or device recovery;
- automatic compiler lowering from Reaper .rpr AST/typed IR into the C command ABI.

The current SVG sink is a real vector output backend, not evidence of GPU acceleration or native desktop rendering. A platform backend must implement the same validated command semantics and pass its own image, DPI, input, accessibility, lifecycle and performance tests before being advertised as supported. The .rpr descriptor layer is present; its compiler/runtime bridge to the native ABI remains a separate integration gate.
