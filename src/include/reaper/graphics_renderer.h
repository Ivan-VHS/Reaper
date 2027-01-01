#ifndef REAPER_GRAPHICS_RENDERER_H
#define REAPER_GRAPHICS_RENDERER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_GRAPHICS_RENDERER_VERSION 1u
#define REAPER_GRAPHICS_MAX_GRADIENT_STOPS 16u
#define REAPER_GRAPHICS_MAX_PATH_COMMANDS 4096u
#define REAPER_GRAPHICS_MAX_STATE_DEPTH 16u

typedef enum {
    REAPER_GRAPHICS_RGBA8_PREMULTIPLIED = 1,
    REAPER_GRAPHICS_BGRA8_PREMULTIPLIED = 2
} ReaperGraphicsPixelFormat;

typedef enum {
    REAPER_GRAPHICS_BLEND_SOURCE_OVER = 1,
    REAPER_GRAPHICS_BLEND_MULTIPLY = 2,
    REAPER_GRAPHICS_BLEND_SCREEN = 3
} ReaperGraphicsBlendMode;

typedef enum {
    REAPER_GRAPHICS_PAINT_SOLID = 1,
    REAPER_GRAPHICS_PAINT_LINEAR = 2,
    REAPER_GRAPHICS_PAINT_RADIAL = 3
} ReaperGraphicsPaintKind;

typedef enum {
    REAPER_GRAPHICS_SPREAD_PAD = 1,
    REAPER_GRAPHICS_SPREAD_REPEAT = 2,
    REAPER_GRAPHICS_SPREAD_REFLECT = 3
} ReaperGraphicsSpread;

typedef enum {
    REAPER_GRAPHICS_FILL_NON_ZERO = 1,
    REAPER_GRAPHICS_FILL_EVEN_ODD = 2
} ReaperGraphicsFillRule;

typedef enum {
    REAPER_GRAPHICS_PATH_MOVE_TO = 1,
    REAPER_GRAPHICS_PATH_LINE_TO = 2,
    REAPER_GRAPHICS_PATH_QUAD_TO = 3,
    REAPER_GRAPHICS_PATH_CUBIC_TO = 4,
    REAPER_GRAPHICS_PATH_CLOSE = 5
} ReaperGraphicsPathOp;

typedef enum {
    REAPER_GRAPHICS_SAMPLE_NEAREST = 1,
    REAPER_GRAPHICS_SAMPLE_BILINEAR = 2
} ReaperGraphicsSampling;

typedef struct {
    float r;
    float g;
    float b;
    float a;
} ReaperGraphicsColor;

typedef struct {
    float offset;
    ReaperGraphicsColor color;
} ReaperGraphicsGradientStop;

typedef struct {
    ReaperGraphicsPaintKind kind;
    ReaperGraphicsColor color;
    float x0;
    float y0;
    float x1;
    float y1;
    float radius;
    const ReaperGraphicsGradientStop *stops;
    size_t stop_count;
    ReaperGraphicsSpread spread;
} ReaperGraphicsPaint;

typedef struct {
    float a;
    float b;
    float c;
    float d;
    float tx;
    float ty;
} ReaperGraphicsTransform;

typedef struct {
    float x;
    float y;
    float width;
    float height;
} ReaperGraphicsRect;

typedef struct {
    ReaperGraphicsPathOp op;
    float x1;
    float y1;
    float x2;
    float y2;
    float x3;
    float y3;
} ReaperGraphicsPathCommand;

typedef struct {
    uint8_t *pixels;
    size_t width;
    size_t height;
    size_t stride_bytes;
    size_t byte_count;
    ReaperGraphicsPixelFormat format;
} ReaperGraphicsSurface;

typedef struct {
    const uint8_t *pixels;
    size_t width;
    size_t height;
    size_t stride_bytes;
    size_t byte_count;
    ReaperGraphicsPixelFormat format;
} ReaperGraphicsImage;

typedef struct {
    const uint8_t *alpha;
    size_t width;
    size_t height;
    size_t stride_bytes;
    size_t byte_count;
    float x;
    float y;
} ReaperGraphicsGlyphMask;

typedef struct {
    float x0;
    float y0;
    float x1;
    float y1;
} ReaperGraphicsEdge;

typedef struct {
    float x;
    int winding;
} ReaperGraphicsIntersection;

typedef struct {
    ReaperGraphicsEdge *edges;
    size_t edge_capacity;
    ReaperGraphicsIntersection *intersections;
    size_t intersection_capacity;
    uint8_t *coverage;
    size_t coverage_capacity;
} ReaperGraphicsScratch;

typedef struct {
    ReaperGraphicsTransform transform;
    int32_t clip_left;
    int32_t clip_top;
    int32_t clip_right;
    int32_t clip_bottom;
    float opacity;
    ReaperGraphicsBlendMode blend_mode;
} ReaperGraphicsState;

typedef struct {
    ReaperGraphicsSurface surface;
    ReaperGraphicsScratch scratch;
    ReaperGraphicsState state;
    ReaperGraphicsState state_stack[REAPER_GRAPHICS_MAX_STATE_DEPTH];
    size_t state_depth;
} ReaperGraphicsRenderer;

/* Surface storage and scratch memory remain owned by the caller. Pixel data
 * is premultiplied RGBA8 or BGRA8. The renderer performs no heap allocation,
 * file access, GPU calls, font discovery or implicit host interaction. */
int reaper_graphics_renderer_init(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsSurface surface,
    ReaperGraphicsScratch scratch
);

int reaper_graphics_clear(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsColor color
);

int reaper_graphics_save(ReaperGraphicsRenderer *renderer);
int reaper_graphics_restore(ReaperGraphicsRenderer *renderer);
int reaper_graphics_set_transform(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsTransform transform
);
int reaper_graphics_concat_transform(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsTransform transform
);

/* Clip rectangles are device-pixel rectangles and are intersected with the
 * current clip. Use save/restore to scope clipping changes. */
int reaper_graphics_clip_rect(
    ReaperGraphicsRenderer *renderer,
    int32_t left,
    int32_t top,
    int32_t right,
    int32_t bottom
);
int reaper_graphics_set_opacity(
    ReaperGraphicsRenderer *renderer,
    float opacity
);
int reaper_graphics_set_blend_mode(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsBlendMode blend_mode
);

int reaper_graphics_fill_path(
    ReaperGraphicsRenderer *renderer,
    const ReaperGraphicsPathCommand *commands,
    size_t command_count,
    ReaperGraphicsFillRule fill_rule,
    const ReaperGraphicsPaint *paint
);

int reaper_graphics_stroke_path(
    ReaperGraphicsRenderer *renderer,
    const ReaperGraphicsPathCommand *commands,
    size_t command_count,
    float width,
    const ReaperGraphicsPaint *paint
);

int reaper_graphics_fill_rect(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsRect rect,
    const ReaperGraphicsPaint *paint
);
int reaper_graphics_fill_round_rect(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsRect rect,
    float radius,
    const ReaperGraphicsPaint *paint
);
int reaper_graphics_fill_ellipse(
    ReaperGraphicsRenderer *renderer,
    ReaperGraphicsRect rect,
    const ReaperGraphicsPaint *paint
);
int reaper_graphics_draw_line(
    ReaperGraphicsRenderer *renderer,
    float x0,
    float y0,
    float x1,
    float y1,
    float width,
    const ReaperGraphicsPaint *paint
);

int reaper_graphics_draw_image(
    ReaperGraphicsRenderer *renderer,
    const ReaperGraphicsImage *image,
    ReaperGraphicsRect destination,
    ReaperGraphicsSampling sampling
);

/* Glyph masks are A8 coverage images with positions already supplied by a
 * host text-shaping provider. Shaping, fallback, bidi and font loading remain
 * host responsibilities; this function only transforms and composites masks. */
int reaper_graphics_draw_glyph_masks(
    ReaperGraphicsRenderer *renderer,
    const ReaperGraphicsGlyphMask *glyphs,
    size_t glyph_count,
    ReaperGraphicsColor color
);

#ifdef __cplusplus
}
#endif

#endif
