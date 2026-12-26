#ifndef REAPER_UI_COMPOSITOR_V2_H
#define REAPER_UI_COMPOSITOR_V2_H

#include "reaper/ui_runtime.h"

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_UI_COMPOSITOR_ABI_V2 2u
#define REAPER_UI_COMPOSITOR_MAX_GRADIENT_STOPS 8u
#define REAPER_UI_COMPOSITOR_MAX_SHADOWS 4u
#define REAPER_UI_COMPOSITOR_PATH_BYTES 1024u
#define REAPER_UI_COMPOSITOR_FONT_BYTES 64u

#define REAPER_UI_PAINT_CLIP_CHILDREN 0x0001u

typedef enum {
    REAPER_UI_FILL_SOLID = 0,
    REAPER_UI_FILL_LINEAR_GRADIENT,
    REAPER_UI_FILL_RADIAL_GRADIENT
} ReaperUiFillKindV2;

typedef enum {
    REAPER_UI_BLEND_NORMAL = 0,
    REAPER_UI_BLEND_MULTIPLY,
    REAPER_UI_BLEND_SCREEN,
    REAPER_UI_BLEND_OVERLAY
} ReaperUiBlendModeV2;

typedef enum {
    REAPER_UI_PRIMITIVE_DEFAULT = 0,
    REAPER_UI_PRIMITIVE_PATH
} ReaperUiPrimitiveOverrideV2;

typedef struct {
    double offset;
    ReaperUiColor color;
} ReaperUiGradientStopV2;

typedef struct {
    double offset_x;
    double offset_y;
    double blur;
    double spread;
    ReaperUiColor color;
    uint8_t reserved[8];
} ReaperUiShadowV2;

typedef struct {
    uint32_t struct_size;
    uint16_t abi_version;
    uint16_t reserved;
    uint32_t flags;
    uint8_t fill_kind;
    uint8_t gradient_stop_count;
    uint8_t shadow_count;
    uint8_t blend_mode;
    uint8_t primitive_override;
    uint8_t transform_enabled;
    uint8_t reserved_flags[2];
    double gradient_x1;
    double gradient_y1;
    double gradient_x2;
    double gradient_y2;
    double gradient_radius;
    ReaperUiGradientStopV2 gradient_stops[REAPER_UI_COMPOSITOR_MAX_GRADIENT_STOPS];
    ReaperUiShadowV2 shadows[REAPER_UI_COMPOSITOR_MAX_SHADOWS];
    double corner_radii[4]; /* top-left, top-right, bottom-right, bottom-left */
    double transform[6];    /* affine matrix: a, b, c, d, e, f */
    double letter_spacing;
    double line_height;
    double filter_blur;
    char font_family[REAPER_UI_COMPOSITOR_FONT_BYTES];
    char path_data[REAPER_UI_COMPOSITOR_PATH_BYTES];
} ReaperUiPaintV2;

typedef struct ReaperUiCompositorV2 ReaperUiCompositorV2;

typedef struct {
    uint32_t struct_size;
    uint16_t abi_version;
    uint16_t reserved;
    const ReaperUiNodeInfo *node;
    const ReaperUiPaintV2 *paint;
    ReaperUiRect clip_bounds;
    double world_transform[6];
    double effective_opacity;
    int has_clip;
} ReaperUiRenderCommandV2;

typedef struct {
    uint32_t struct_size;
    uint16_t abi_version;
    uint16_t reserved;
    void *context;
    int (*begin)(void *context, double width, double height);
    int (*draw_node)(void *context, const ReaperUiRenderCommandV2 *command);
    int (*end)(void *context);
} ReaperUiRendererV2;

/* The base scene is borrowed and must outlive the compositor. */
ReaperUiResult reaper_ui_compositor_v2_create(ReaperUiScene *scene,
                                               ReaperUiCompositorV2 **out_compositor);
void reaper_ui_compositor_v2_destroy(ReaperUiCompositorV2 *compositor);
void reaper_ui_paint_v2_init(ReaperUiPaintV2 *paint);
ReaperUiResult reaper_ui_paint_v2_validate(const ReaperUiPaintV2 *paint);
ReaperUiResult reaper_ui_compositor_v2_set_paint(ReaperUiCompositorV2 *compositor,
                                                  uint32_t node_id,
                                                  const ReaperUiPaintV2 *paint);
ReaperUiResult reaper_ui_compositor_v2_get_paint(const ReaperUiCompositorV2 *compositor,
                                                  uint32_t node_id,
                                                  ReaperUiPaintV2 *out_paint);
ReaperUiResult reaper_ui_compositor_v2_render(const ReaperUiCompositorV2 *compositor,
                                               const ReaperUiRendererV2 *renderer);
ReaperUiResult reaper_ui_compositor_v2_render_svg(const ReaperUiCompositorV2 *compositor,
                                                   char *buffer,
                                                   size_t buffer_capacity,
                                                   size_t *out_bytes);

#ifdef __cplusplus
}
#endif
#endif
