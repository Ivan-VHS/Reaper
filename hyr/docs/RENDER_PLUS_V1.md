# HYR Native Render Plus v1

HYR Render Plus is an additive C17 software-rendering module for the HopeYouRise engine in Reaper. It keeps the current engine ABI intact and adds bounded native 2D and 3D algorithms that operate on caller-owned memory.

## 2D methods (12)

1. `hyr2d_clip_rect` — overflow-safe viewport clipping.
2. `hyr2d_clear_rect` — clipped row-wise surface clear.
3. `hyr2d_fill_gradient_v` — deterministic vertical ARGB gradient.
4. `hyr2d_line_aa` — Liang–Barsky clipping plus Xiaolin-Wu-style antialiasing.
5. `hyr2d_fill_triangle` — Q8 edge-function rasterization with a top-left fill rule.
6. `hyr2d_blit_nearest` — clipped nearest-neighbor scaling.
7. `hyr2d_blit_bilinear` — fixed-point bilinear sampling with premultiplied-alpha filtering.
8. `hyr2d_blit_affine` — inverse affine sprite sampling in Q16.16.
9. `hyr2d_nine_slice` — nine-patch panel and UI-skin rendering.
10. `hyr2d_downsample_box2x` — bounded 2× box-filter mip reduction.
11. `hyr2d_composite` — source-over, additive, multiply and screen compositing.
12. `hyr2d_draw_sdf` — antialiased signed-distance-field mask rendering.

## 3D methods (13)

1. `hyr3d_mat4_multiply` — alias-safe column-major 4×4 composition.
2. `hyr3d_mat4_transform` — homogeneous point transformation.
3. `hyr3d_frustum_extract` — normalized planes for a 0..w clip-depth convention.
4. `hyr3d_aabb_visible` — positive-vertex frustum rejection.
5. `hyr3d_clip_triangle` — bounded Sutherland–Hodgman clipping against six clip planes.
6. `hyr3d_perspective_interpolate` — reciprocal-w corrected four-channel attributes.
7. `hyr3d_depth24_test_and_write` — 24-bit reversed-Z test/write.
8. `hyr3d_morton_offset` — Morton/Z-order address for square power-of-two tiles.
9. `hyr3d_raster_triangle` — Q8 edge-function coverage, top-left rule, perspective-correct ARGB and reversed-Z.
10. `hyr3d_tangent_basis` — orthonormal tangent frame with handedness.
11. `hyr3d_ggx_lighting` — Cook–Torrance GGX microfacet direct-light evaluation.
12. `hyr3d_tonemap_aces` — ACES fitted curve plus linear-to-sRGB output.
13. `hyr3d_bin_light_rect` — transactional screen-tile light binning with capacity preflight.

## Integration

The public API is `hyr/include/hyr/hyr_render_plus.h`. The implementation is part of the existing `hyr` static library; no new runtime or external package is introduced. Build and test through the normal HYR commands:

```sh
cmake -S hyr -B build/hyr -DCMAKE_BUILD_TYPE=Release
cmake --build build/hyr --parallel
ctest --test-dir build/hyr --output-on-failure
```

## Contracts and limits

- C17; no heap allocation, file access, device access, window creation or implicit host effects.
- Caller owns every surface, depth buffer, texture and tile list for the duration of the call.
- Surfaces use ARGB8888 straight-alpha storage; bilinear filtering premultiplies internally to prevent transparent-edge color bleed.
- A surface is limited to 16,384 pixels per axis. Input raster coordinates are bounded to ±32,768 pixels in Q8.8 representation.
- 3D matrices are column-major. Clip space is `-w <= x <= w`, `-w <= y <= w`, `0 <= z <= w`. Depth uses reversed-Z: larger 24-bit values are closer and the clear value is zero.
- 3D triangle rasterization expects post-viewport Q8.8 screen coordinates and positive reciprocal-w values. The caller clips and projects vertices first.
- Source and destination buffers must not overlap. The API validates lengths and strides but cannot prove ownership or pointer provenance.
- Morton offsets are dense only for square power-of-two dimensions, which the API enforces.
- Light-bin appends are all-or-nothing across all touched tiles; counts are not partially advanced on capacity failure.

This increment is a native CPU software renderer and a set of rendering primitives. It is not a Vulkan, Direct3D, Metal or WebGPU backend, does not present to a window and does not claim measured superiority over id Tech or Carmack-era renderers. Performance comparisons require repeatable target-hardware benchmarks; this module instead provides explicit algorithmic improvements and reproducible tests.
