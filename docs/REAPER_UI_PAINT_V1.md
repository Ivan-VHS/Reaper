# Reaper UI Paint v1

**Schema:** \`reaper.ui-paint.v1\`  
**Native ABI:** C17, \`REAPER_UI_PAINT_ABI_V1 = 1\`  
**Library:** \`reaper_ui_paint\`  
**Public API:** \`include/reaper/ui_paint.h\`  
**Implementation:** \`src/ui_paint.c\`  
**Native tests:** \`tests/test_ui_paint.c\`  
**Reaper contract:** \`stdlib/ui_paint.rpr\`

## Purpose

UI Paint is a bounded vector-paint layer for intricate application surfaces, design previews, icons, diagrams and visual assets. It complements the semantic UI scene and layout systems: layout decides where components belong; UI Paint describes how a visual element is drawn.

The first implementation emits real, deterministic SVG. It does not pretend that a valid scene was submitted to a GPU or displayed in a native window.

## v1 capabilities

- Rectangles, rounded rectangles, ellipses, lines, text and vector paths.
- Move, line, quadratic Bézier, cubic Bézier and close path commands.
- Solid fills plus linear and radial gradients with up to eight alpha-aware stops.
- Independent solid strokes with width, cap, join and dash-array controls.
- Per-element affine transforms and rectangular clipping.
- Bounded Gaussian drop shadows and six blend modes.
- Explicit font family, size, weight and alignment metadata.
- Script-free SVG export with XML escaping and bounded output buffers.
- Scene visibility toggles and insertion-order paint layering.

Coordinates are logical scene units. Each node's \`x\` and \`y\` define its local origin; its geometry and path commands are local to that origin. An enabled affine transform is applied after the node origin is incorporated. Gradient and clip coordinates are local to the node.

## C API

Include \`reaper/ui_paint.h\` and link \`reaper_ui_paint\`.

The normal sequence is:

1. Create a scene with a fixed viewport and bounded node capacity.
2. Add validated elements. The scene copies path commands and text/font strings into owned storage.
3. Render to a caller-owned SVG buffer.
4. Destroy the scene.

Limits are deliberate: 512 elements per scene, 256 commands per path, eight gradient stops, eight dash entries, 1,024 bytes of text and 96 bytes of font-family metadata. Invalid values fail at insertion, not half-way through export. Rendering never opens files, fetches assets or executes scripts.

## Reaper source contract

\`stdlib/ui_paint.rpr\` publishes the versioned feature catalogue and validation helpers for colors, gradient stops, affine transforms and clips. It owns portable authoring policy. The native C17 leaf owns SVG serialization. A future native/GPU adapter must consume the same validated data and prove platform support independently.

## Build and verification

~~~sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper_ui_paint reaper-ui-paint-tests
ctest --test-dir build -R native-ui-paint-v1 --output-on-failure
~~~

The focused conformance test covers gradients, alpha stops, cubic and quadratic paths, clipping, transforms, shadows, blend modes, stroke dashes, text escaping, visibility, invalid descriptors, capacity limits and short output buffers.

## Explicit boundaries

v1 is a vector export layer, not a full replacement for native UI toolkits. It does not include raster decoding, image/video/3D nodes, SVG import, arbitrary filter graphs, masks, text shaping or glyph fallback, font discovery, GPU command submission, animation scheduling, native windows, pointer dispatch or accessibility-tree publication. SVG text uses the declared font metadata; final shaping and fallback belong to the display host. Unsupported native/GPU behavior must be reported as unavailable rather than simulated.
