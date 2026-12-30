# Reaper UI Runtime v1

**Schema:** \`reaper.ui-runtime.v1\`  
**Native ABI:** C17, \`REAPER_UI_RUNTIME_ABI_V1 = 1\`  
**Library:** \`reaper_ui_runtime\`  
**Public API:** \`include/reaper/ui_runtime.h\`  
**Implementation:** \`src/ui_runtime.c\`  
**Native tests:** \`tests/test_ui_runtime.c\`  
**Maturity:** retained-mode scene core, deterministic layout, renderer ABI v1, advanced vector compositor ABI v2, SVG reference output, hit testing, focus traversal and accessibility metadata implemented. Native platform hosts, source-language bindings and complete widget/input services remain adapter work.

## Ownership

Reaper owns the canonical UI scene: component identity, parent/child relationships, layout declarations, visibility and enabled state, focusability, interaction metadata, accessible names and semantic theme values. A renderer receives already-laid-out primitives and paints them. A native host owns operating-system responsibilities such as window creation, physical input delivery, font shaping/measurement, platform accessibility publication, display/DPI notifications, frame scheduling and GPU/device access.

This is one scene model with interchangeable renderer adapters, not a separate application state machine per toolkit. An adapter must not become the owner of navigation, permissions, command policy, application data or product lifecycle. This follows the existing Reaper Studio host/bridge ownership contracts. Studio remains on its existing native desktop path until a separately implemented and verified adapter replaces a specific host surface.

## Implemented in v1

- **Bounded retained scene:** up to 4,096 nodes per scene, maximum tree depth 64, stable monotonically assigned node IDs and bounded copies of names, text, labels and local asset keys.
- **Primitives:** containers, rectangles, rounded rectangles, ellipses, lines, text and local image assets.
- **Layout:** absolute, row, column and fixed-column grid containers; minimum/preferred/maximum dimensions; padding, gap and grow weights; logical-pixel geometry; deterministic recalculation when the viewport changes.
- **Renderer ABI:** versioned C callback table for begin, primitive drawing and end. Callback return value zero means success. A failed draw still closes the frame through the end callback.
- **SVG reference renderer:** dependency-free SVG output, XML escaping, bounded output storage and restricted relative asset keys (\`assets/...\` or \`./...\`). This is a real renderer for the supported primitive set and a preview/regression backend, not a native window host.
- **Interaction geometry:** hit-testing in the same depth-first order used for painting; forward and backward cyclic focus traversal through visible, enabled focusable nodes.
- **Accessibility metadata:** semantic roles and accessible names are carried with nodes. Interactive or focusable controls need a non-generic role, non-empty accessible name and focus eligibility to pass scene validation.
- **Semantic themes:** dark and light mappings using the IVHS Triad 22 palette, plus explicit danger, success and information colors.
- **Fractional device scale:** each scene stores independent X/Y scale factors from 0.5x through 4.0x while retaining logical-pixel layout. Logical rectangles convert to conservative physical bounds by flooring the origin and ceiling the far edges; integer overflow is rejected.
- **Bounded damage tracking:** up to 64 logical-pixel dirty rectangles are clipped to the viewport and coalesced when overlapping or touching. Queue overflow collapses to one full-viewport invalidation. Initial creation, node insertion, layout and scale changes invalidate the full scene; text, visibility and enabled-state changes invalidate affected bounds.
- **Fail-closed bounds:** invalid numbers, contradictory constraints, overlong strings, unsupported flags, unsafe image keys, invalid scale factors and undersized output buffers return explicit error codes.

## Minimal C example

~~~c
#include "reaper/ui_runtime.h"

#include <stdlib.h>

int main(void) {
    ReaperUiScene *scene = NULL;
    ReaperUiNodeDesc panel = {0};
    ReaperUiNodeDesc title = {0};
    uint32_t panel_id = 0;
    uint32_t title_id = 0;
    char svg[16384];
    size_t svg_bytes = 0;

    if (reaper_ui_scene_create(800.0, 520.0, 32, &scene) != REAPER_UI_OK)
        return EXIT_FAILURE;

    panel.name = "main-panel";
    panel.kind = REAPER_UI_NODE_CONTAINER;
    panel.layout = REAPER_UI_LAYOUT_COLUMN;
    panel.width = 800.0;
    panel.height = 520.0;
    panel.padding = 24.0;
    panel.gap = 12.0;
    panel.visible = 1;
    panel.enabled = 1;
    panel.style.opacity = 1.0;
    panel.style.fill = (ReaperUiColor){20, 20, 20, 255};

    if (reaper_ui_scene_add_node(scene, &panel, &panel_id) != REAPER_UI_OK)
        goto fail;

    title.name = "page-title";
    title.parent_id = panel_id;
    title.kind = REAPER_UI_NODE_TEXT;
    title.width = 752.0;
    title.height = 36.0;
    title.text = "Reaper UI Runtime";
    title.role = REAPER_UI_ROLE_HEADING;
    title.accessible_name = "Reaper UI Runtime";
    title.visible = 1;
    title.enabled = 1;
    title.style.opacity = 1.0;
    title.style.font_size = 24.0;
    title.style.font_weight = 700;
    title.style.fill = (ReaperUiColor){255, 255, 255, 255};

    if (reaper_ui_scene_add_node(scene, &title, &title_id) != REAPER_UI_OK)
        goto fail;
    if (reaper_ui_scene_layout(scene, 800.0, 520.0) != REAPER_UI_OK)
        goto fail;
    if (reaper_ui_scene_validate_accessibility(scene) != REAPER_UI_OK)
        goto fail;
    if (reaper_ui_scene_render_svg(scene, svg, sizeof svg, &svg_bytes) != REAPER_UI_OK)
        goto fail;

    (void)title_id;
    (void)svg_bytes;
    reaper_ui_scene_destroy(scene);
    return EXIT_SUCCESS;

fail:
    reaper_ui_scene_destroy(scene);
    return EXIT_FAILURE;
}
~~~

The public header is the field/function reference. \`node_capacity\` includes the implicit root. Set \`style.opacity\` explicitly: zero means fully transparent. \`fill.a\` and \`stroke.a\` independently control fill and stroke transparency.

## Build and verify

~~~sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper_ui_runtime reaper-ui-runtime-tests reaper-ui-compositor-v2-tests
ctest --test-dir build -R 'native-ui-(runtime-v1|compositor-v2)' --output-on-failure
~~~

The runtime is built as the reaper_ui_runtime C17 library and links to the existing reaper_ui_extent leaf for validated dimension resolution. Tests cover scene creation, tree bounds, row/column/grid layouts, accessibility checks, paint-order hit testing, focus traversal, visibility and enabled state, SVG escaping, local assets, renderer callbacks and failure cleanup, fractional device scales, outward pixel rounding, dirty-region coalescing, queue overflow fallback, themes and undersized output buffers.

The Reaper-language policy module is studio/ui_runtime_rendering_v1.rpr; its executable conformance fixture is tests/ui_runtime_rendering_conformance.rpr, run by tests/test_ui_runtime_rendering.py. It validates the supported scale range, outward-rounding policy, bounded damage-queue profile and viewport-clipped region shape.

## Backend contract

A backend initializes a \`ReaperUiRenderer\` with the exact ABI version and the callbacks it supports. \`reaper_ui_scene_render()\` calls \`begin\`, emits nodes in parent-first depth-first paint order, then calls \`end\`. The host translates logical-pixel rectangles into its native coordinate space and preserves paint order.

Potential adapters include the existing Tk/Win32 Studio surface, Qt Widgets, a strictly render-only Qt Quick surface, macOS native drawing, Wayland/X11 hosts and GPU-backed vector/raster engines. These are extension points, not claims that those adapters are present in this change. Each adapter needs real platform tests before being considered supported.

## UI Compositor v2

The additive compositor is documented in [REAPER_UI_COMPOSITOR_V2.md](REAPER_UI_COMPOSITOR_V2.md). It uses a sidecar paint record per retained-scene node so the v1 scene and renderer ABI remain source- and binary-compatible. The CMake target now builds both scene runtime and compositor v2. The compositor adds linear/radial gradients, up to four shadows, blur filters, four-corner radii, restricted SVG vector paths, affine transform composition, rectangular child clipping, inherited opacity, blend modes and font-family/letter-spacing/line-height metadata. Its SVG reference renderer emits actual SVG markup for these features.

The compositor is a renderer core, not a native desktop host. A host can consume the v2 renderer callback ABI, but a Windows/Wayland/macOS surface, input/IME integration, GPU acceleration and direct .rpr binding still require separate implementations and platform tests.

## Explicit v1 boundaries

This release does **not** claim to replace every UI framework or provide a complete cross-platform application toolkit. The following are not implemented here:

- native windows, OS event loops, input translation, text editing/composition, clipboard, drag-and-drop, menus, dialogs and native control semantics;
- font shaping, glyph fallback, wrapping, bidirectional text and intrinsic text measurement;
- scroll containers, virtualization, docking, splitters, full constraint solving, component-level responsive breakpoints and animation/timeline scheduling; Basic rectangular child clipping is implemented by compositor v2.
- raster decoding, SVG parsing as an asset input format, masks, advanced path boolean/stroke operations, video, 3D, GPU submission, batching, caching and frame pacing; compositor v2 supports bounded SVG path input, gradients, shadows, blur filters and affine transforms.
- per-platform host adapters, native accessibility-tree bridging, high-DPI/display listeners and hardware-backed rendering;
- Reaper \`.rpr\` syntax, parser/AST integration, source-language lowering, standard-library bindings or hot reload of a running native scene.

The SVG backend is not evidence of native desktop/mobile rendering. Damage tracking is an invalidation contract only: the current renderer ABI still paints the scene in full, and a host must explicitly consume dirty regions and implement partial-frame rendering. Scale conversion does not query a monitor or change a native window; the host supplies scale notifications and applies the returned device bounds. A backend is conformant only when it consumes this scene ABI and passes native-window, keyboard, pointer, accessibility, DPI and visual-regression tests. Unsupported surfaces must report unavailable rather than simulate success.

## Next implementation gates

1. Direct .rpr scene construction and paint-v2 bindings, with golden fixtures shared by the reference runtime and C17 renderer.
2. A real Windows host adapter, followed by Wayland/X11 and macOS adapters, including DPI, input, focus and accessibility integration.
3. Font shaping, glyph fallback, bidirectional text, wrapping and intrinsic text measurement.
4. Scroll containers, virtualization, responsive breakpoints, docking, animation scheduling and richer constraints.
5. Raster codecs, SVG asset ingestion, masks, vector-path stroke/boolean operations and GPU-backed rendering with device-specific visual evidence.
6. Native host integration into Reaper Studio and then Qt/native platform hosts under the same scene contract.

These gates can evolve independently while preserving one scene and one semantic ownership model.
