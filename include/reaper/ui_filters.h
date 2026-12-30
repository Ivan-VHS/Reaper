#ifndef REAPER_UI_FILTERS_H
#define REAPER_UI_FILTERS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_UI_FILTER_MAX_NODES 24u
#define REAPER_UI_FILTER_MAX_EDGE 4096u
#define REAPER_UI_FILTER_MAX_BYTES (64u * 1024u * 1024u)

typedef enum {
    REAPER_UI_FILTER_OK = 0,
    REAPER_UI_FILTER_INVALID_ARGUMENT,
    REAPER_UI_FILTER_CAPACITY_EXCEEDED,
    REAPER_UI_FILTER_OUT_OF_MEMORY,
    REAPER_UI_FILTER_INVALID_GRAPH,
    REAPER_UI_FILTER_UNSUPPORTED
} ReaperUiFilterResult;

typedef struct {
    uint32_t width;
    uint32_t height;
    size_t stride;
    uint8_t *pixels;
} ReaperUiRgba8Surface;

static inline int same_surface_extent(const ReaperUiRgba8Surface *a,
                                      const ReaperUiRgba8Surface *b) {
    return a != NULL && b != NULL && a->width == b->width && a->height == b->height;
}

typedef enum {
    REAPER_UI_FILTER_GAUSSIAN_BLUR = 0,
    REAPER_UI_FILTER_COLOR_MATRIX,
    REAPER_UI_FILTER_OFFSET,
    REAPER_UI_FILTER_FLOOD,
    REAPER_UI_FILTER_SOURCE_ALPHA,
    REAPER_UI_FILTER_COMPOSITE,
    REAPER_UI_FILTER_BLEND,
    REAPER_UI_FILTER_ALPHA_MASK,
    REAPER_UI_FILTER_LUMINANCE_MASK
} ReaperUiFilterKind;

typedef enum {
    REAPER_UI_COMPOSITE_OVER = 0,
    REAPER_UI_COMPOSITE_IN,
    REAPER_UI_COMPOSITE_OUT,
    REAPER_UI_COMPOSITE_ATOP,
    REAPER_UI_COMPOSITE_XOR
} ReaperUiCompositeOperator;

typedef enum {
    REAPER_UI_BLEND_NORMAL = 0,
    REAPER_UI_BLEND_MULTIPLY,
    REAPER_UI_BLEND_SCREEN,
    REAPER_UI_BLEND_OVERLAY,
    REAPER_UI_BLEND_DARKEN,
    REAPER_UI_BLEND_LIGHTEN,
    REAPER_UI_BLEND_DIFFERENCE
} ReaperUiBlendMode;

typedef struct {
    ReaperUiFilterKind kind;
    int32_t input_a;
    int32_t input_b;
    union {
        struct { double sigma_x, sigma_y; } blur;
        struct { double values[20]; } color_matrix;
        struct { double dx, dy; } offset;
        struct { uint8_t r, g, b, a; } flood;
        struct { ReaperUiCompositeOperator operation; } composite;
        struct { ReaperUiBlendMode mode; } blend;
        struct { int invert; } mask;
    } parameters;
} ReaperUiFilterPrimitive;

typedef struct {
    size_t count;
    ReaperUiFilterPrimitive nodes[REAPER_UI_FILTER_MAX_NODES];
} ReaperUiFilterGraph;

int reaper_ui_rgba8_surface_valid(const ReaperUiRgba8Surface *surface);
void reaper_ui_filter_graph_init(ReaperUiFilterGraph *graph);
ReaperUiFilterResult reaper_ui_filter_graph_add(ReaperUiFilterGraph *graph,
                                                 const ReaperUiFilterPrimitive *node);
ReaperUiFilterResult reaper_ui_filter_graph_apply(const ReaperUiFilterGraph *graph,
                                                   const ReaperUiRgba8Surface *source,
                                                   ReaperUiRgba8Surface *destination);
ReaperUiFilterResult reaper_ui_filter_mask_combine(uint8_t *destination,
                                                    const uint8_t *source,
                                                    size_t pixel_count,
                                                    unsigned operation);
const char *reaper_ui_filter_result_name(ReaperUiFilterResult result);

#ifdef __cplusplus
}
#endif
#endif
