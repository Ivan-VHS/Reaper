#ifndef REAPER_STUDIO_SPATIAL_RENDERER_H
#define REAPER_STUDIO_SPATIAL_RENDERER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_STUDIO_SPATIAL_RENDERER_MAX_EDGE 2048u
#define REAPER_STUDIO_SPATIAL_RENDERER_ABI_V1 1u

typedef struct ReaperStudioSpatialRenderer ReaperStudioSpatialRenderer;

typedef struct {
    double time_seconds;
    double pointer_x;
    double pointer_y;
    int window_focused;
    int reduced_motion;
} ReaperStudioSpatialFrame;

typedef enum {
    REAPER_STUDIO_SPATIAL_RENDER_OK = 0,
    REAPER_STUDIO_SPATIAL_RENDER_INVALID_ARGUMENT,
    REAPER_STUDIO_SPATIAL_RENDER_OUT_OF_MEMORY,
    REAPER_STUDIO_SPATIAL_RENDER_MESH_FAILED
} ReaperStudioSpatialRenderResult;

/* The renderer is a bounded C17 software rasterizer. It creates real extruded
 * meshes through the shared Reaper spatial geometry core and shades them into
 * a caller-independent BGRA-compatible pixel surface. */
ReaperStudioSpatialRenderResult reaper_studio_spatial_renderer_create(
    uint32_t width, uint32_t height, ReaperStudioSpatialRenderer **out_renderer);
void reaper_studio_spatial_renderer_destroy(ReaperStudioSpatialRenderer *renderer);
ReaperStudioSpatialRenderResult reaper_studio_spatial_renderer_resize(
    ReaperStudioSpatialRenderer *renderer, uint32_t width, uint32_t height);
ReaperStudioSpatialRenderResult reaper_studio_spatial_renderer_render(
    ReaperStudioSpatialRenderer *renderer, const ReaperStudioSpatialFrame *frame);
const uint32_t *reaper_studio_spatial_renderer_pixels(
    const ReaperStudioSpatialRenderer *renderer);
uint32_t reaper_studio_spatial_renderer_width(
    const ReaperStudioSpatialRenderer *renderer);
uint32_t reaper_studio_spatial_renderer_height(
    const ReaperStudioSpatialRenderer *renderer);
const char *reaper_studio_spatial_renderer_result_name(
    ReaperStudioSpatialRenderResult result);

#ifdef __cplusplus
}
#endif
#endif
