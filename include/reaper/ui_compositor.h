#ifndef REAPER_UI_COMPOSITOR_H
#define REAPER_UI_COMPOSITOR_H

#include "reaper/ui_runtime.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_UI_COMPOSITOR_ABI_V1 1u
#define REAPER_UI_COMPOSITOR_MAX_DIMENSION 8192u
#define REAPER_UI_COMPOSITOR_MAX_DAMAGE_DIMENSION 1000000u
#define REAPER_UI_COMPOSITOR_MAX_GRADIENT_STOPS 16u
#define REAPER_UI_COMPOSITOR_MAX_DAMAGE_RECTS 64u

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} ReaperUiPremultipliedPixel;

/* Pixels are stored as premultiplied RGBA8 bytes in R, G, B, A order.
 * The caller owns the memory and must provide stride_bytes * height bytes. */
typedef struct {
    uint8_t *pixels;
    uint32_t width;
    uint32_t height;
    size_t stride_bytes;
} ReaperUiSurface;

typedef struct ReaperUiDamageList {
    ReaperUiRect rects[REAPER_UI_COMPOSITOR_MAX_DAMAGE_RECTS];
    size_t count;
    uint32_t width;
    uint32_t height;
    int full_damage;
} ReaperUiDamageList;

typedef enum {
    REAPER_UI_BLEND_NORMAL = 0,
    REAPER_UI_BLEND_MULTIPLY,
    REAPER_UI_BLEND_SCREEN,
    REAPER_UI_BLEND_OVERLAY,
    REAPER_UI_BLEND_DARKEN,
    REAPER_UI_BLEND_LIGHTEN,
    REAPER_UI_BLEND_COLOR_DODGE,
    REAPER_UI_BLEND_DIFFERENCE,
    REAPER_UI_BLEND_EXCLUSION
} ReaperUiBlendMode;

typedef enum {
    REAPER_UI_BLUR_EDGE_CLAMP = 0,
    REAPER_UI_BLUR_EDGE_TRANSPARENT
} ReaperUiBlurEdgeMode;

typedef enum {
    REAPER_UI_RENDER_PASS_BACKGROUND = 0,
    REAPER_UI_RENDER_PASS_GEOMETRY,
    REAPER_UI_RENDER_PASS_EFFECTS,
    REAPER_UI_RENDER_PASS_TEXT,
    REAPER_UI_RENDER_PASS_OVERLAYS
} ReaperUiRenderPass;

typedef struct {
    ReaperUiRenderPass passes[5];
    size_t count;
} ReaperUiPassPlan;

typedef struct {
    double m[9];
} ReaperUiTransform2D;

typedef struct {
    double offset;
    ReaperUiColor color;
} ReaperUiGradientStop;

typedef int (*ReaperUiTextPainter)(
    void *context,
    ReaperUiSurface *surface,
    const ReaperUiRect *bounds,
    const ReaperUiRect *clip,
    const ReaperUiStyle *style,
    const char *text);

typedef int (*ReaperUiImagePainter)(
    void *context,
    ReaperUiSurface *surface,
    const ReaperUiRect *bounds,
    const ReaperUiRect *clip,
    const ReaperUiStyle *style,
    const char *asset_key);

/* clip is in device pixels. Keep this object at a stable address after init:
 * the embedded renderer callback context points back to the adapter. */
typedef struct {
    ReaperUiSurface *surface;
    ReaperUiRect clip;
    int has_clip;
    double scale;
    ReaperUiBlendMode blend_mode;
    ReaperUiTextPainter draw_text;
    ReaperUiImagePainter draw_image;
    void *host_context;
    ReaperUiRenderer renderer;
} ReaperUiCompositorRenderer;

ReaperUiResult reaper_ui_surface_validate(const ReaperUiSurface *surface,
                                          size_t *out_required_bytes);
ReaperUiResult reaper_ui_surface_clear(ReaperUiSurface *surface, ReaperUiColor color);
ReaperUiResult reaper_ui_surface_fill_rect(
    ReaperUiSurface *surface, const ReaperUiRect *bounds, const ReaperUiRect *clip,
    ReaperUiColor color, double opacity, ReaperUiBlendMode mode);
ReaperUiResult reaper_ui_surface_fill_rounded_rect(
    ReaperUiSurface *surface, const ReaperUiRect *bounds, const ReaperUiRect *clip,
    double radius, ReaperUiColor color, double opacity, ReaperUiBlendMode mode);
ReaperUiResult reaper_ui_surface_fill_ellipse(
    ReaperUiSurface *surface, const ReaperUiRect *bounds, const ReaperUiRect *clip,
    ReaperUiColor color, double opacity, ReaperUiBlendMode mode);
ReaperUiResult reaper_ui_surface_draw_line(
    ReaperUiSurface *surface, const ReaperUiRect *line, const ReaperUiRect *clip,
    ReaperUiColor color, double width, double opacity, ReaperUiBlendMode mode);
ReaperUiResult reaper_ui_surface_fill_linear_gradient(
    ReaperUiSurface *surface, const ReaperUiRect *bounds, const ReaperUiRect *clip,
    double x0, double y0, double x1, double y1,
    const ReaperUiGradientStop *stops, size_t stop_count,
    double opacity, ReaperUiBlendMode mode);
ReaperUiResult reaper_ui_surface_composite(
    ReaperUiSurface *destination, const ReaperUiSurface *source,
    const ReaperUiRect *clip, double opacity, ReaperUiBlendMode mode);
/* scratch must hold at least stride_bytes * height bytes and must not alias
 * the surface pixel allocation. */
ReaperUiResult reaper_ui_surface_gaussian_blur(
    ReaperUiSurface *surface, uint8_t *scratch, size_t scratch_bytes,
    uint32_t radius, ReaperUiBlurEdgeMode edge_mode);

ReaperUiResult reaper_ui_pixel_blend(
    ReaperUiPremultipliedPixel *destination,
    const ReaperUiPremultipliedPixel *source,
    ReaperUiBlendMode mode);
ReaperUiResult reaper_ui_snap_coordinate(
    double logical_coordinate, double scale, int hairline,
    double *out_device_coordinate);

ReaperUiResult reaper_ui_damage_init(
    ReaperUiDamageList *damage, uint32_t width, uint32_t height);
ReaperUiResult reaper_ui_damage_add(
    ReaperUiDamageList *damage, const ReaperUiRect *rect);
ReaperUiResult reaper_ui_damage_clear(ReaperUiDamageList *damage);

ReaperUiResult reaper_ui_pass_plan_default(ReaperUiPassPlan *out_plan);
ReaperUiResult reaper_ui_pass_plan_validate(const ReaperUiPassPlan *plan);

ReaperUiResult reaper_ui_transform_identity(ReaperUiTransform2D *out_transform);
ReaperUiResult reaper_ui_transform_point(
    const ReaperUiTransform2D *transform, double x, double y,
    double *out_x, double *out_y);

/* Text shaping and image decoding are explicit host callbacks; missing callbacks fail closed. */
ReaperUiResult reaper_ui_compositor_renderer_init(
    ReaperUiCompositorRenderer *adapter,
    ReaperUiSurface *surface,
    double scale,
    const ReaperUiRect *clip,
    ReaperUiBlendMode mode,
    ReaperUiTextPainter draw_text,
    ReaperUiImagePainter draw_image,
    void *host_context);
const ReaperUiRenderer *reaper_ui_compositor_renderer_backend(
    const ReaperUiCompositorRenderer *adapter);

#ifdef __cplusplus
}
#endif

#endif
