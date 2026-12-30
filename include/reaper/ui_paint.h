#ifndef REAPER_UI_PAINT_H
#define REAPER_UI_PAINT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_UI_PAINT_ABI_V1 1u
#define REAPER_UI_PAINT_MAX_NODES 512u
#define REAPER_UI_PAINT_MAX_PATH_COMMANDS 256u
#define REAPER_UI_PAINT_MAX_GRADIENT_STOPS 8u
#define REAPER_UI_PAINT_MAX_DASHES 8u
#define REAPER_UI_PAINT_TEXT_BYTES 1024u
#define REAPER_UI_PAINT_FONT_BYTES 96u
#define REAPER_UI_PAINT_GEOMETRY_MAX 1000000.0

typedef enum {
    REAPER_PAINT_OK = 0,
    REAPER_PAINT_INVALID_ARGUMENT,
    REAPER_PAINT_CAPACITY_EXCEEDED,
    REAPER_PAINT_BUFFER_TOO_SMALL,
    REAPER_PAINT_OUT_OF_MEMORY
} ReaperPaintResult;

typedef enum {
    REAPER_PAINT_RECT = 0,
    REAPER_PAINT_ROUNDED_RECT,
    REAPER_PAINT_ELLIPSE,
    REAPER_PAINT_LINE,
    REAPER_PAINT_PATH,
    REAPER_PAINT_TEXT
} ReaperPaintKind;

typedef enum {
    REAPER_PAINT_SOLID = 0,
    REAPER_PAINT_LINEAR_GRADIENT,
    REAPER_PAINT_RADIAL_GRADIENT
} ReaperPaintSourceKind;

typedef enum {
    REAPER_PAINT_BLEND_NORMAL = 0,
    REAPER_PAINT_BLEND_MULTIPLY,
    REAPER_PAINT_BLEND_SCREEN,
    REAPER_PAINT_BLEND_OVERLAY,
    REAPER_PAINT_BLEND_DARKEN,
    REAPER_PAINT_BLEND_LIGHTEN
} ReaperPaintBlendMode;

typedef enum {
    REAPER_PAINT_CAP_BUTT = 0,
    REAPER_PAINT_CAP_ROUND,
    REAPER_PAINT_CAP_SQUARE
} ReaperPaintLineCap;

typedef enum {
    REAPER_PAINT_JOIN_MITER = 0,
    REAPER_PAINT_JOIN_ROUND,
    REAPER_PAINT_JOIN_BEVEL
} ReaperPaintLineJoin;

typedef enum {
    REAPER_PAINT_PATH_MOVE = 0,
    REAPER_PAINT_PATH_LINE,
    REAPER_PAINT_PATH_QUAD,
    REAPER_PAINT_PATH_CUBIC,
    REAPER_PAINT_PATH_CLOSE
} ReaperPaintPathKind;

typedef struct {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;
} ReaperPaintColor;

typedef struct {
    double offset;
    ReaperPaintColor color;
} ReaperPaintGradientStop;

typedef struct {
    ReaperPaintSourceKind kind;
    ReaperPaintColor solid;
    size_t stop_count;
    ReaperPaintGradientStop stops[REAPER_UI_PAINT_MAX_GRADIENT_STOPS];
    /* Linear: x1/y1 -> x2/y2. Radial: x1/y1 is center, radius is radius. */
    double x1;
    double y1;
    double x2;
    double y2;
    double radius;
} ReaperPaintSource;

typedef struct {
    int enabled;
    ReaperPaintColor color;
    double offset_x;
    double offset_y;
    double blur_radius;
} ReaperPaintShadow;

typedef struct {
    ReaperPaintSource fill;
    ReaperPaintColor stroke;
    double stroke_width;
    double opacity;
    ReaperPaintLineCap line_cap;
    ReaperPaintLineJoin line_join;
    size_t dash_count;
    double dash[REAPER_UI_PAINT_MAX_DASHES];
    ReaperPaintBlendMode blend_mode;
    ReaperPaintShadow shadow;
} ReaperPaintStyle;

typedef struct {
    ReaperPaintPathKind kind;
    double x1;
    double y1;
    double x2;
    double y2;
    double x3;
    double y3;
} ReaperPaintPathCommand;

typedef struct {
    int enabled;
    double a;
    double b;
    double c;
    double d;
    double e;
    double f;
} ReaperPaintTransform;

typedef struct {
    int enabled;
    double x;
    double y;
    double width;
    double height;
} ReaperPaintClip;

typedef struct {
    ReaperPaintKind kind;
    double x;
    double y;
    double width;
    double height;
    double corner_radius;
    ReaperPaintStyle style;
    ReaperPaintTransform transform;
    ReaperPaintClip clip;
    const ReaperPaintPathCommand *path;
    size_t path_count;
    const char *text;
    const char *font_family;
    double font_size;
    uint16_t font_weight;
    int text_align; /* 0=start, 1=center, 2=end */
} ReaperPaintNodeDesc;

typedef struct ReaperPaintScene ReaperPaintScene;

/* A bounded vector scene. node_capacity is capped by REAPER_UI_PAINT_MAX_NODES. */
ReaperPaintResult reaper_paint_scene_create(double width, double height, size_t node_capacity,
                                             ReaperPaintScene **out_scene);
void reaper_paint_scene_destroy(ReaperPaintScene *scene);
size_t reaper_paint_scene_node_count(const ReaperPaintScene *scene);
ReaperPaintResult reaper_paint_scene_add_node(ReaperPaintScene *scene,
                                               const ReaperPaintNodeDesc *description,
                                               uint32_t *out_node_id);
ReaperPaintResult reaper_paint_scene_set_visible(ReaperPaintScene *scene, uint32_t node_id,
                                                  int visible);
/* Writes deterministic, script-free SVG. No filesystem or network access occurs. */
ReaperPaintResult reaper_paint_scene_render_svg(const ReaperPaintScene *scene, char *buffer,
                                                 size_t buffer_capacity, size_t *out_bytes);
const char *reaper_paint_result_name(ReaperPaintResult result);

#ifdef __cplusplus
}
#endif
#endif
