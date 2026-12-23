#ifndef HYR_RENDER_PLUS_H
#define HYR_RENDER_PLUS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_RENDER_MAX_DIMENSION 16384u
#define HYR3D_CLIP_VERTEX_CAPACITY 12u
#define HYR3D_MAX_LIGHTS_PER_TILE 256u

typedef enum HyrRenderStatus {
    HYR_RENDER_OK = 0,
    HYR_RENDER_INVALID,
    HYR_RENDER_BUFFER_SMALL,
    HYR_RENDER_OVERFLOW
} HyrRenderStatus;

typedef struct HyrRenderSurface {
    uint32_t *pixels;
    size_t buffer_bytes;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_pixels;
} HyrRenderSurface;

typedef struct HyrRenderTexture {
    const uint32_t *pixels;
    size_t buffer_bytes;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_pixels;
} HyrRenderTexture;

typedef struct Hyr2DRect {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} Hyr2DRect;

typedef struct Hyr2DPointQ8 {
    int32_t x;
    int32_t y;
} Hyr2DPointQ8;

typedef struct Hyr2DAffineQ16 {
    int32_t m00;
    int32_t m01;
    int32_t m02;
    int32_t m10;
    int32_t m11;
    int32_t m12;
} Hyr2DAffineQ16;

typedef enum Hyr2DBlendMode {
    HYR2D_BLEND_SOURCE_OVER = 0,
    HYR2D_BLEND_ADD = 1,
    HYR2D_BLEND_MULTIPLY = 2,
    HYR2D_BLEND_SCREEN = 3
} Hyr2DBlendMode;

/* 2D: clipping, fills, AA, affine sampling and texture filtering. */
HyrRenderStatus hyr2d_clip_rect(const HyrRenderSurface *surface, Hyr2DRect rect, Hyr2DRect *out_rect);
HyrRenderStatus hyr2d_clear_rect(HyrRenderSurface surface, Hyr2DRect rect, uint32_t argb);
HyrRenderStatus hyr2d_fill_gradient_v(HyrRenderSurface surface, Hyr2DRect rect, uint32_t top_argb, uint32_t bottom_argb);
HyrRenderStatus hyr2d_line_aa(HyrRenderSurface surface, Hyr2DPointQ8 a, Hyr2DPointQ8 b, uint32_t argb);
HyrRenderStatus hyr2d_fill_triangle(HyrRenderSurface surface, Hyr2DPointQ8 a, Hyr2DPointQ8 b, Hyr2DPointQ8 c, uint32_t argb);
HyrRenderStatus hyr2d_blit_nearest(HyrRenderSurface dst, const HyrRenderTexture *src, Hyr2DRect src_rect, Hyr2DRect dst_rect);
HyrRenderStatus hyr2d_blit_bilinear(HyrRenderSurface dst, const HyrRenderTexture *src, Hyr2DRect src_rect, Hyr2DRect dst_rect);
HyrRenderStatus hyr2d_blit_affine(HyrRenderSurface dst, const HyrRenderTexture *src, Hyr2DRect dst_rect, Hyr2DAffineQ16 dst_to_src);
HyrRenderStatus hyr2d_nine_slice(HyrRenderSurface dst, const HyrRenderTexture *src, Hyr2DRect src_rect, Hyr2DRect dst_rect, uint32_t left, uint32_t top, uint32_t right, uint32_t bottom);
HyrRenderStatus hyr2d_downsample_box2x(HyrRenderSurface dst, const HyrRenderTexture *src);
HyrRenderStatus hyr2d_composite(HyrRenderSurface dst, const HyrRenderTexture *src, Hyr2DRect src_rect, int32_t dst_x, int32_t dst_y, Hyr2DBlendMode mode);
HyrRenderStatus hyr2d_draw_sdf(HyrRenderSurface dst, const uint8_t *mask, size_t mask_bytes, uint32_t mask_width, uint32_t mask_height, uint32_t mask_pitch, int32_t dst_x, int32_t dst_y, uint8_t edge, uint8_t softness, uint32_t argb);

/* 3D: column-major matrices, Vulkan-style clip volume, reversed-Z and PBR. */
typedef struct Hyr3DVec3 { float x, y, z; } Hyr3DVec3;
typedef struct Hyr3DVec4 { float x, y, z, w; } Hyr3DVec4;
typedef struct Hyr3DClipVertex {
    Hyr3DVec4 clip;
    float attributes[4];
} Hyr3DClipVertex;
typedef struct Hyr3DPlane { float x, y, z, w; } Hyr3DPlane;
typedef struct Hyr3DFrustum { Hyr3DPlane planes[6]; } Hyr3DFrustum;
typedef struct Hyr3DVertex {
    int32_t x_q8;
    int32_t y_q8;
    uint32_t depth24;
    float reciprocal_w;
    uint32_t color_argb;
} Hyr3DVertex;
typedef struct Hyr3DTarget {
    uint32_t *color_argb;
    uint32_t *depth24;
    size_t color_bytes;
    size_t depth_bytes;
    uint32_t width;
    uint32_t height;
    uint32_t pitch_pixels;
} Hyr3DTarget;
typedef struct Hyr3DTileBins {
    uint16_t *counts;
    uint16_t *light_indices;
    size_t counts_bytes;
    size_t indices_bytes;
    uint32_t tiles_x;
    uint32_t tiles_y;
    uint32_t max_per_tile;
} Hyr3DTileBins;

HyrRenderStatus hyr3d_mat4_multiply(const float a[16], const float b[16], float out[16]);
HyrRenderStatus hyr3d_mat4_transform(const float matrix[16], Hyr3DVec4 point, Hyr3DVec4 *out);
HyrRenderStatus hyr3d_frustum_extract(const float view_projection[16], Hyr3DFrustum *out);
HyrRenderStatus hyr3d_aabb_visible(const Hyr3DFrustum *frustum, Hyr3DVec3 min, Hyr3DVec3 max, int *visible);
HyrRenderStatus hyr3d_clip_triangle(const Hyr3DClipVertex triangle[3], Hyr3DClipVertex *out_vertices, size_t capacity, size_t *required);
HyrRenderStatus hyr3d_perspective_interpolate(const float barycentric[3], const float reciprocal_w[3], const float attributes[3][4], float out_attributes[4]);
HyrRenderStatus hyr3d_depth24_test_and_write(uint32_t *depth_buffer, size_t depth_count, size_t index, uint32_t depth24, int *passed);
HyrRenderStatus hyr3d_morton_offset(uint32_t width, uint32_t height, uint32_t x, uint32_t y, size_t *out_offset);
HyrRenderStatus hyr3d_raster_triangle(Hyr3DTarget target, Hyr3DVertex a, Hyr3DVertex b, Hyr3DVertex c);
HyrRenderStatus hyr3d_tangent_basis(Hyr3DVec3 normal, Hyr3DVec3 tangent, float handedness, Hyr3DVec3 *out_normal, Hyr3DVec3 *out_tangent, Hyr3DVec3 *out_bitangent);
HyrRenderStatus hyr3d_ggx_lighting(Hyr3DVec3 normal, Hyr3DVec3 view, Hyr3DVec3 light, Hyr3DVec3 albedo, float roughness, float metallic, Hyr3DVec3 *out_linear_rgb);
HyrRenderStatus hyr3d_tonemap_aces(Hyr3DVec3 hdr_rgb, float exposure, uint32_t *out_argb);
HyrRenderStatus hyr3d_bin_light_rect(Hyr3DTileBins bins, uint32_t viewport_width, uint32_t viewport_height, uint32_t tile_size, Hyr2DRect screen_rect, uint16_t light_index);

#ifdef __cplusplus
}
#endif
#endif
