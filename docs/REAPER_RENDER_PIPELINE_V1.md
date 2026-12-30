# Reaper UI Render Pipeline v1

**Schema:** \`reaper.ui-render-pipeline.v1\`  
**Reaper policy source:** \`frameworks/ui_ux/reaper_render_pipeline.rpr\`  
**Native API:** \`include/reaper/ui_compositor.h\`  
**Native implementation:** \`src/ui_compositor.c\`  
**Scene runtime:** \`include/reaper/ui_runtime.h\`, \`src/ui_runtime.c\`  
**Native tests:** \`tests/test_ui_compositor.c\`, \`tests/test_ui_runtime.c\`  
**Reaper conformance:** \`tests/reaper_render_pipeline_conformance.rpr\`

## Purpose and ownership

This increment extends the existing Reaper retained-mode UI runtime. It does not create a second widget tree, a parallel Studio renderer or an audio/DSP engine.

- **Reaper** owns the semantic scene, portable render contracts, theme roles, render-pass ordering policy and the deterministic CPU reference compositor.
- **The selected native host** owns window presentation, input delivery, font shaping, glyph rasterization, image decoding, display color management, scheduling and device lifecycle.
- **DAK** owns OS/kernel/device and GPU-driver integration. Vulkan, Direct3D 12, Metal, OpenGL and WebGPU are host capabilities, not claims that this library opens a device.
- **Reaper Studio** may consume the same scene and renderer ABI through a native adapter. Existing Studio shell ownership is unchanged.
- **JSFX or other effect UI consumers** may consume semantic theme metadata through a host bridge. This change does not add audio-thread work, DSP code or a second audio runtime.

The CPU path is a reference renderer for predictable raster and composition behavior. It is not a GPU performance claim.

## Implemented vertical slice

### Native CPU reference compositor

\`ReaperUiSurface\` is a caller-owned, bounded RGBA8 surface in premultiplied-alpha form. Surface dimensions are limited to 8192 by 8192, row stride is checked, and arithmetic is checked before any pixel loop.

Implemented operations:

- Clear and source-over compositing using premultiplied alpha.
- Rectangle, rounded-rectangle, ellipse and segment rasterization with a fixed 4×4 coverage grid.
- Rectangular clipping and bounded surface intersection.
- Spatially linear multi-stop gradients (2–16 ordered stops).
- Nine blend modes: normal, multiply, screen, overlay, darken, lighten, color-dodge, difference and exclusion.
- Separable Gaussian blur with caller-provided scratch storage, radius 0–16, and clamp/transparent edge policies.
- Offscreen surface composition when source and destination dimensions match.
- Logical-to-device scale conversion and pixel/hairline snapping.
- Homogeneous 3×3 point transformation.
- Damage-region clipping and merging; overflow promotes the list to full-surface damage.
- A canonical five-pass order contract: background, geometry, effects, text, overlays.

Gradient geometry is linear in the supplied coordinate vector. Color channels are currently interpolated in the supplied 8-bit channel domain; the CPU path does not claim linear-light, HDR or wide-gamut colorimetry.

### Existing scene runtime integration

The compositor is exposed as a \`ReaperUiRenderer\` adapter, so the existing scene traversal, layout, accessibility metadata, focus order and hit-test behavior remain authoritative. Text and image operations are delegated to explicit host callbacks. A missing callback fails the render rather than silently producing an empty control.

The adapter scales node bounds and style metrics into device pixels. An optional clip is expressed in surface/device-pixel coordinates. The surface and adapter are caller-owned; keep the adapter at a stable address for the lifetime of the renderer callback table, and clear the surface explicitly before a full redraw.

Scene mutations are connected to damage tracking. Text, visibility and enabled-state changes mark the node dirty and merge its logical bounds into the scene damage list; adding a node and relayout promote the scene to full damage. `reaper_ui_scene_clear_damage` acknowledges the frame and clears node dirty bits. The retained renderer still walks the full depth-first tree: it does not yet cull unaffected nodes, replay cached subtrees or batch five separately cached render passes. Hosts can use the scene damage list to clip a redraw while those traversal optimizations remain pending.

## API and limits

| Area | Current contract |
|---|---|
| Surface storage | RGBA8 premultiplied alpha; caller-owned pixels and blur scratch |
| Bounds | Maximum 8192×8192; stride and required byte count validated |
| Rasterization | Rect, rounded rect, ellipse and line; 4×4 coverage sampling |
| Gradients | Spatial linear; 2–16 ordered stops from offset 0 to 1 |
| Blur | Separable Gaussian; radius 0–16; clamp or transparent edges |
| Blend modes | Nine named modes in \`ReaperUiBlendMode\` |
| Damage | Up to 64 merged rectangles, then full-damage fallback |
| Transforms | 3×3 homogeneous transform for points; not yet wired into the retained tree |
| Typography | Host callback boundary; no bundled HarfBuzz or shaping engine |
| Images | Host callback boundary; no bundled decoder or texture atlas |
| GPU | Capability descriptor only; native GPU adapter remains external |

## Render backend and theme contracts

\`frameworks/ui_ux/reaper_render_pipeline.rpr\` defines:

- Versioned backend descriptors and a finite feature vocabulary.
- Host-verified capability gating and fail-closed fallback selection.
- The CPU reference backend's implemented feature set.
- A canonical render pass order.
- Bounded clipping and surface profile validation.
- Semantic theme-role validation, scale and reduced-motion policy.
- Frame-budget guidance that degrades optional effects before essential interaction.
- A compact/expanded responsive density decision.

A host must set \`host_verified\` only after its own initialization and capability checks succeed. Reaper does not infer Vulkan/D3D12/Metal support from a driver name or machine model.

## Honest coverage of the 55-point brief

| # | Capability | Status in this increment |
|---:|---|---|
| 1 | Retained scene graph | **Existing v1 + dirty flags**; explicit hierarchy, bounds and node-level invalidation |
| 2 | GPU backends | **Host contract only**; CPU reference is implemented |
| 3 | Offscreen targets | **Partial** caller-owned surfaces and composition; no persistent FBO cache |
| 4 | Render passes | **Partial** fixed pass-plan contract; current scene walk remains depth-first |
| 5 | Dirty rectangles | **Partial** bounded damage list is connected to node setters and relayout; renderer traversal still redraws all nodes |
| 6 | Pixel snapping | **Implemented API** for scaled coordinates and hairlines |
| 7 | HDR / wide gamut | **Host contract only**; CPU surface is RGBA8 |
| 8 | Premultiplied alpha | **Implemented** and validated |
| 9 | Layer isolation | **Partial** explicit offscreen composition; no automatic group isolation |
| 10 | VSync / VRR pacing | **Host-owned**; frame-budget policy only |
| 11 | Bézier / SDF paths | **Not implemented**; current primitive set is retained |
| 12 | Superellipse and per-corner radii | **Not implemented** |
| 13 | Stroke alignment and dash patterns | **Partial** existing stroke descriptors; no full stroke engine |
| 14 | Boolean path operations | **Not implemented** |
| 15 | Multi-stop gradients | **Partial** linear gradient only; radial, sweep and mesh absent |
| 16 | Procedural pattern tiling | **Not implemented** |
| 17 | 2D/2.5D transforms | **Partial** 3×3 point transform; not integrated into scene traversal |
| 18 | Geometric / alpha hit-testing | **Existing v1** bounds-based hit testing; path/alpha tests absent |
| 19 | Gaussian / Dual-Kawase blur | **Partial** separable Gaussian, radius capped at 16 |
| 20 | Backdrop blur | **Not implemented** |
| 21 | Multi-layer shadows | **Not implemented** |
| 22 | Specular / rim lighting | **Not implemented** |
| 23 | Noise / grain / dithering | **Not implemented** |
| 24 | Custom shader passes | **Host contract only** |
| 25 | Nine blend modes | **Implemented** |
| 26 | Clipping and alpha masks | **Partial** rectangular clip; alpha/luminance masks absent |
| 27 | Physical material simulation | **Not implemented**; visual descriptors elsewhere remain host hints |
| 28 | Complex text shaping / bidi | **Host callback only** |
| 29 | Variable fonts | **Not implemented** |
| 30 | Glyph hinting / subpixel rendering | **Host-owned** |
| 31 | Layered text effects | **Host callback boundary**; native glyph effects absent |
| 32 | Typographic metrics | **Host-owned** |
| 33 | Smart truncation and hyphenation | **Not implemented** |
| 34 | Rich inline spans | **Not implemented** |
| 35 | Font and emoji fallback | **Host-owned** |
| 36 | Flex/stack/grid composition | **Existing v1** row, column, grid and absolute layout |
| 37 | Container queries | **Partial** responsive density policy; no automatic query engine |
| 38 | DPI-independent units | **Partial** logical scene units plus adapter scale |
| 39 | List/tree virtualization | **Not implemented** |
| 40 | Docking and split views | **Studio-owned integration**; no compositor docking engine |
| 41 | Constraint anchoring | **Not implemented** |
| 42 | Timeline and keyframes | **Not implemented** |
| 43 | UI state-machine transitions | **Not implemented** |
| 44 | Non-blocking micro-animation | **Host-owned**; no animation scheduler |
| 45 | Physics-driven motion | **Not implemented in compositor** |
| 46 | Cursor and delayed tooltip system | **Host-owned** |
| 47 | Fine input gestures | **Host-owned** |
| 48 | Reduced motion | **Implemented policy contract**; no animation engine yet |
| 49 | Semantic design tokens | **Partial** validated semantic roles; no cascading token resolver |
| 50 | High contrast / WCAG / APCA | **Partial** theme flags; no new contrast certifier in this module |
| 51 | Texture atlas and compression | **Not implemented** |
| 52 | Hot reload | **Not implemented** |
| 53 | Render profiler | **Not implemented** |
| 54 | Theme schema validation | **Implemented v1 validation**; migrations and transactional rollback absent |
| 55 | Golden-image tests | **Partial** pixel-level deterministic unit tests; no golden snapshot harness |

## Build and verification

Configure and build the native slice:

\`\`\`sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper_ui_runtime reaper-ui-runtime-tests reaper-ui-compositor-tests
ctest --test-dir build --output-on-failure -R "native-ui-runtime-v1|native-ui-compositor-v1"
\`\`\`

Check the Reaper policy module and conformance fixture with the repository's configured Reaper runner:

\`\`\`sh
python -m reaper --check frameworks/ui_ux/reaper_render_pipeline.rpr
python -m reaper tests/reaper_render_pipeline_conformance.rpr
\`\`\`

The C unit tests exercise premultiplied-alpha invariants, blend modes, shapes, clipping, gradients, blur, damage merging and overflow, scene dirty propagation, snapping, projective transform failure, render-pass order, host callbacks and failure handling.

## Explicit next gates

1. Add clipped incremental traversal that skips clean subtrees while preserving paint and hit-test order.
2. Add group isolation and stable offscreen caching without mutating scene ownership.
3. Add real native text shaping (including bidi and variable fonts) through a separately versioned host ABI.
4. Add path geometry, full stroke semantics, masks, radial/sweep gradients and shadow primitives.
5. Add a verified native host renderer; keep GPU device ownership and driver work in DAK.
6. Add actual Studio host wiring, theme hot reload, inspector counters and golden-image CI.
7. Validate JSFX/theme consumers via a host bridge without moving rendering work onto an audio callback.

Only the CPU reference compositor and the contracts described above are part of this increment. Native device rendering, full typographic parity and the remaining roadmap rows are not implied by the presence of descriptors.
