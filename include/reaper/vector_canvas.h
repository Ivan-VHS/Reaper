#ifndef REAPER_VECTOR_CANVAS_H
#define REAPER_VECTOR_CANVAS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_VECTOR_CANVAS_ABI_V1 1U
#define REAPER_VECTOR_CANVAS_MAX_PATHS 1024U
#define REAPER_VECTOR_CANVAS_MAX_COMMANDS 16384U
#define REAPER_VECTOR_CANVAS_MAX_GRADIENTS 64U
#define REAPER_VECTOR_CANVAS_MAX_STOPS 8U
#define REAPER_VECTOR_CANVAS_ID_BYTES 64U
#define REAPER_VECTOR_CANVAS_MAX_EXTENT 1000000.0

typedef enum ReaperVectorStatus {
    REAPER_VECTOR_OK = 0,
    REAPER_VECTOR_INVALID_ARGUMENT,
    REAPER_VECTOR_CAPACITY_EXCEEDED,
    REAPER_VECTOR_DUPLICATE_ID,
    REAPER_VECTOR_NOT_FOUND,
    REAPER_VECTOR_INVALID_PATH,
    REAPER_VECTOR_BUFFER_TOO_SMALL
} ReaperVectorStatus;

typedef enum ReaperVectorGradientKind {
    REAPER_VECTOR_GRADIENT_LINEAR = 1,
    REAPER_VECTOR_GRADIENT_RADIAL = 2
} ReaperVectorGradientKind;

typedef enum ReaperVectorPathVerb {
    REAPER_VECTOR_MOVE_TO = 1,
    REAPER_VECTOR_LINE_TO,
    REAPER_VECTOR_QUAD_TO,
    REAPER_VECTOR_CUBIC_TO,
    REAPER_VECTOR_CLOSE
} ReaperVectorPathVerb;

typedef struct ReaperVectorColor {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint8_t alpha;
} ReaperVectorColor;

typedef struct ReaperVectorGradientStop {
    double offset;
    ReaperVectorColor color;
} ReaperVectorGradientStop;

typedef struct ReaperVectorGradientDesc {
    const char *id;
    ReaperVectorGradientKind kind;
    /* Linear: x1/y1 to x2/y2. Radial: center x1/y1 and radius x2. */
    double x1;
    double y1;
    double x2;
    double y2;
    const ReaperVectorGradientStop *stops;
    size_t stop_count;
} ReaperVectorGradientDesc;

typedef struct ReaperVectorPathCommand {
    ReaperVectorPathVerb verb;
    /* MOVE/LINE use x/y; QUAD uses x1/y1 and x/y; CUBIC uses all six. */
    double x1;
    double y1;
    double x2;
    double y2;
    double x;
    double y;
} ReaperVectorPathCommand;

typedef struct ReaperVectorPathDesc {
    const char *id;
    int32_t z_order;
    const ReaperVectorPathCommand *commands;
    size_t command_count;
    /* Optional SVG matrix [a, b, c, d, e, f]. NULL means identity. */
    const double *transform;
    int fill_enabled;
    ReaperVectorColor fill;
    const char *fill_gradient_id;
    int stroke_enabled;
    ReaperVectorColor stroke;
    double stroke_width;
    double opacity;
} ReaperVectorPathDesc;

typedef struct ReaperVectorScene ReaperVectorScene;

/*
 * Creates a bounded scene. A zero gradient_capacity is valid; paths and
 * commands must have non-zero capacity. The scene owns all copied data.
 */
ReaperVectorStatus reaper_vector_scene_create(
    double width,
    double height,
    size_t path_capacity,
    size_t command_capacity,
    size_t gradient_capacity,
    ReaperVectorScene **out_scene
);
void reaper_vector_scene_destroy(ReaperVectorScene *scene);

ReaperVectorStatus reaper_vector_scene_add_gradient(
    ReaperVectorScene *scene,
    const ReaperVectorGradientDesc *description
);
ReaperVectorStatus reaper_vector_scene_add_path(
    ReaperVectorScene *scene,
    const ReaperVectorPathDesc *description
);

/*
 * Emits a deterministic SVG document. Pass buffer=NULL/capacity=0 to query
 * the required byte count; the result is REAPER_VECTOR_BUFFER_TOO_SMALL.
 * out_bytes excludes the trailing NUL. Insufficient buffers are not written.
 */
ReaperVectorStatus reaper_vector_scene_render_svg(
    const ReaperVectorScene *scene,
    char *buffer,
    size_t buffer_capacity,
    size_t *out_bytes
);

size_t reaper_vector_scene_path_count(const ReaperVectorScene *scene);
size_t reaper_vector_scene_command_count(const ReaperVectorScene *scene);
size_t reaper_vector_scene_gradient_count(const ReaperVectorScene *scene);
const char *reaper_vector_status_name(ReaperVectorStatus status);

#ifdef __cplusplus
}
#endif

#endif
