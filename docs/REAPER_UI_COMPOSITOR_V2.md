# Reaper UI Compositor v2

**ABI:** C17, REAPER_UI_COMPOSITOR_ABI_V2 = 2  
**Library:** reaper_ui_runtime  
**Public API:** include/reaper/ui_compositor_v2.h  
**Implementation:** src/ui_compositor_v2.c  
**Tests:** tests/test_ui_compositor_v2.c

## Purpose

Compositor v2 extends Reaper's retained-mode UI scene with a versioned paint and renderer contract for high-fidelity application surfaces. It deliberately leaves the v1 scene structs and renderer ABI unchanged. Each node receives an independent, bounded paint record in a compositor sidecar; layout, node identity, accessibility and interaction remain owned by the existing scene runtime.

This is a real rendering backend contract, not a catalogue of UI mockups: the reference renderer emits SVG for the supported paint operations, while native providers can consume the same render-command stream and draw into their own surfaces.

## Visual capabilities

- Paints: solid fill, linear and radial gradients, with up to eight ordered color stops.
- Depth and materials: up to four drop-shadow layers per node, independent blur/spread/offset/color, plus Gaussian source blur and alpha-aware compositing.
- Geometry: independent top-left, top-right, bottom-right and bottom-left radii; rounded-rectangle paths; bounded SVG path overrides for common move/line/curve/arc/close commands.
- Scene composition: affine 2D transforms, composed parent-to-child transforms, inherited opacity, normal/multiply/screen/overlay blend modes and rectangular clipping of descendants.
- Typography metadata: font-family selection, letter spacing and line-height hints. Final glyph shaping, fallback, wrapping and bidirectional layout belong to a font/text host service.
- Output: a generic versioned renderer callback ABI and bounded SVG serialization for visual previews, export and regression fixtures.

## C API

Create the compositor after creating the scene:

~~~c
ReaperUiCompositorV2 *compositor = NULL;
ReaperUiPaintV2 paint;

if (reaper_ui_compositor_v2_create(scene, &compositor) != REAPER_UI_OK)
    return EXIT_FAILURE;

reaper_ui_paint_v2_init(&paint);
paint.fill_kind = REAPER_UI_FILL_LINEAR_GRADIENT;
paint.gradient_stop_count = 2;
paint.gradient_stops[0].offset = 0.0;
paint.gradient_stops[0].color = (ReaperUiColor){18, 24, 40, 255};
paint.gradient_stops[1].offset = 1.0;
paint.gradient_stops[1].color = (ReaperUiColor){74, 42, 130, 255};
paint.shadow_count = 1;
paint.shadows[0].offset_y = 12.0;
paint.shadows[0].blur = 28.0;
paint.shadows[0].spread = 0.0;
paint.shadows[0].color = (ReaperUiColor){0, 0, 0, 96};

if (reaper_ui_compositor_v2_set_paint(compositor, card_id, &paint) != REAPER_UI_OK)
    goto fail;

if (reaper_ui_compositor_v2_render_svg(compositor, svg, svg_capacity, &svg_bytes) != REAPER_UI_OK)
    goto fail;

/* The compositor borrows the scene. Destroy it before destroying the scene. */
reaper_ui_compositor_v2_destroy(compositor);
~~~

All paint records are initialized with reaper_ui_paint_v2_init. Validate caller-authored records with reaper_ui_paint_v2_validate before storing them. REAPER_UI_PAINT_CLIP_CHILDREN clips descendants to the node's transformed rectangular bounds. Transforms use the SVG/C affine matrix order (a, b, c, d, e, f).

A native provider receives ReaperUiRenderCommandV2: node metadata, paint record, composed world transform, effective opacity and inherited clip rectangle. The provider begins a frame, draws each command in stable parent-first order and closes the frame. A failed draw still triggers the renderer end callback.

## Safety and determinism

- Paint ABI version, structure size, reserved fields and unknown flag bits are checked.
- Gradient stop count is bounded; offsets must be monotonic and span 0 through 1.
- Shadow count, radii, transforms, blur, spread, opacity and typography values have finite numeric bounds.
- Singular affine transforms are rejected.
- Font families accept a restricted printable character set; path data accepts only SVG path commands, numbers and separators. XML and event-handler injection characters are rejected.
- The SVG output buffer is caller-owned and bounded. Insufficient capacity returns REAPER_UI_BUFFER_TOO_SMALL.
- The compositor borrows the scene and does not execute commands, load arbitrary files or grant device capabilities.

## Build and verify

~~~sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper_ui_runtime reaper-ui-runtime-tests reaper-ui-compositor-v2-tests
ctest --test-dir build -R 'native-ui-(runtime-v1|compositor-v2)' --output-on-failure
~~~

The v2 conformance test exercises gradient and multi-shadow serialization, clip inheritance, affine transforms, opacity composition, custom paths, text metadata, validation failures and renderer cleanup after a drawing error.

## Explicit boundaries

Compositor v2 does not yet bind .rpr syntax or the Graphics Minimums scene packet directly to the C17 scene. It does not instantiate a native operating-system window. The SVG renderer is a concrete vector-output backend, not evidence of GPU acceleration or native-window conformance.

Still required: .rpr scene/paint bindings; native Windows, Wayland/X11 and macOS hosts; keyboard/pointer/IME and accessibility bridging; font shaping and advanced text layout; scroll/virtualization/responsive layout; raster asset codecs, masks, full vector-path operations and GPU-backed submission. Each platform is supported only after its own build, input, DPI, accessibility and visual-regression tests pass.
