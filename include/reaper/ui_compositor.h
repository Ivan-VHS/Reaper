#ifndef REAPER_UI_COMPOSITOR_H
#define REAPER_UI_COMPOSITOR_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_UI_COMPOSITOR_ABI_V1 1u
#define REAPER_UI_COMPOSITOR_MAX_COMMANDS 8192u
#define REAPER_UI_COMPOSITOR_MAX_PATH_SEGMENTS 1024u
#define REAPER_UI_COMPOSITOR_MAX_GRADIENT_STOPS 16u
#define REAPER_UI_COMPOSITOR_MAX_EXTENT 1000000.0
#define REAPER_UI_COMPOSITOR_MAX_OUTPUT 67108864u
#define REAPER_UI_COMPOSITOR_MAX_ASSET_KEY 256u

typedef enum {
    REAPER_UI_COMP_OK = 0,
    REAPER_UI_COMP_INVALID_ARGUMENT,
    REAPER_UI_COMP_INVALID_SCENE,
    REAPER_UI_COMP_INVALID_COMMAND,
    REAPER_UI_COMP_UNSAFE_ASSET,
    REAPER_UI_COMP_BUFFER_TOO_SMALL
} ReaperUiCompResult;

typedef enum {
    REAPER_UI_COMP_RECT = 0,
    REAPER_UI_COMP_ROUNDED_RECT,
    REAPER_UI_COMP_ELLIPSE,
    REAPER_UI_COMP_LINE,
    REAPER_UI_COMP_PATH,
    REAPER_UI_COMP_IMAGE
} ReaperUiCompKind;

typedef enum {
    REAPER_UI_COMP_PAINT_NONE = 0,
    REAPER_UI_COMP_PAINT_SOLID,
    REAPER_UI_COMP_PAINT_LINEAR,
    REAPER_UI_COMP_PAINT_RADIAL
} ReaperUiCompPaintKind;

typedef enum {
    REAPER_UI_COMP_PATH_MOVE = 0,
    REAPER_UI_COMP_PATH_LINE,
    REAPER_UI_COMP_PATH_QUAD,
    REAPER_UI_COMP_PATH_CUBIC,
    REAPER_UI_COMP_PATH_CLOSE
} ReaperUiCompPathKind;

typedef enum {
    REAPER_UI_COMP_BLEND_NORMAL = 0,
    REAPER_UI_COMP_BLEND_MULTIPLY,
    REAPER_UI_COMP_BLEND_SCREEN,
    REAPER_UI_COMP_BLEND_OVERLAY,
    REAPER_UI_COMP_BLEND_DARKEN,
    REAPER_UI_COMP_BLEND_LIGHTEN
} ReaperUiCompBlend;

typedef enum {
    REAPER_UI_COMP_IMAGE_CONTAIN = 0,
    REAPER_UI_COMP_IMAGE_COVER,
    REAPER_UI_COMP_IMAGE_STRETCH
} ReaperUiCompImageFit;

typedef enum {
    REAPER_UI_COMP_FILL_NONZERO = 0,
    REAPER_UI_COMP_FILL_EVENODD
} ReaperUiCompFillRule;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} ReaperUiCompColor;

typedef struct {
    double offset;
    ReaperUiCompColor color;
} ReaperUiCompGradientStop;

typedef struct {
    ReaperUiCompPaintKind kind;
    ReaperUiCompColor color;
    /* Linear gradient endpoints, or radial center/radius/focal point. */
    double x1;
    double y1;
    double x2;
    double y2;
    double radius;
    const ReaperUiCompGradientStop *stops;
    size_t stop_count;
} ReaperUiCompPaint;

typedef struct {
    ReaperUiCompColor color;
    double width;
} ReaperUiCompStroke;

typedef struct {
    int enabled;
    double offset_x;
    double offset_y;
    double blur;
    double spread;
    ReaperUiCompColor color;
} ReaperUiCompShadow;

typedef struct {
    double a;
    double b;
    double c;
    double d;
    double e;
    double f;
} ReaperUiCompTransform;

typedef struct {
    ReaperUiCompPathKind kind;
    double x1;
    double y1;
    double x2;
    double y2;
    double x3;
    double y3;
} ReaperUiCompPathSegment;

typedef struct {
    double x;
    double y;
    double width;
    double height;
} ReaperUiCompRect;

typedef struct {
    ReaperUiCompKind kind;
    ReaperUiCompRect bounds;
    double corner_radius;
    double opacity;
    ReaperUiCompPaint fill;
    ReaperUiCompStroke stroke;
    ReaperUiCompShadow shadow;
    ReaperUiCompTransform transform;
    int has_transform;
    ReaperUiCompRect clip;
    int has_clip;
    ReaperUiCompBlend blend;
    ReaperUiCompFillRule fill_rule;
    ReaperUiCompImageFit image_fit;
    const ReaperUiCompPathSegment *path;
    size_t path_count;
    const char *asset_key;
} ReaperUiCompCommand;

typedef struct {
    uint32_t abi_version;
    double width;
    double height;
    ReaperUiCompColor background;
    const ReaperUiCompCommand *commands;
    size_t command_count;
} ReaperUiCompositorDesc;

/* Validates all descriptors before rendering; no device or filesystem access occurs. */
ReaperUiCompResult reaper_ui_compositor_validate(const ReaperUiCompositorDesc *description);
/* Writes bounded SVG markup; image asset keys remain host-resolved. */
ReaperUiCompResult reaper_ui_compositor_render_svg(const ReaperUiCompositorDesc *description,
                                                    char *buffer, size_t capacity,
                                                    size_t *out_bytes);
const char *reaper_ui_compositor_result_name(ReaperUiCompResult result);

#ifdef __cplusplus
}
#endif
#endif
