#ifndef REAPER_STUDIO_SPATIAL_RENDERER_H
#define REAPER_STUDIO_SPATIAL_RENDERER_H

#include "reaper/ui_spatial.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_STUDIO_SPATIAL_RENDERER_MAX_EDGE 2048u
#define REAPER_STUDIO_SPATIAL_RENDERER_ABI_V1 1u

#define REAPER_STUDIO_SPATIAL_MATERIAL_COUNT 5u

typedef enum {
    REAPER_STUDIO_SPATIAL_MATERIAL_OBSIDIAN = 0,
    REAPER_STUDIO_SPATIAL_MATERIAL_GRAPHITE,
    REAPER_STUDIO_SPATIAL_MATERIAL_GLASS,
    REAPER_STUDIO_SPATIAL_MATERIAL_GOLD,
    REAPER_STUDIO_SPATIAL_MATERIAL_IVORY
} ReaperStudioSpatialMaterialId;

typedef struct {
    uint32_t schema_version;
    float camera_skew;
    float camera_lift;
    float parallax_pixels;
    float pulse_rate;
    float bloom_strength;
    float hover_lift;
    float hover_emission;
    float hover_spring_mass;
    float hover_spring_stiffness;
    float hover_spring_damping;
    float hover_shadow;
    float idle_shadow;
    float key_direction[3];
    float key_color[3];
    float key_intensity;
    float fill_direction[3];
    float fill_color[3];
    float fill_intensity;
    float rim_color[3];
    float rim_intensity;
    ReaperUiSpatialMaterial materials[REAPER_STUDIO_SPATIAL_MATERIAL_COUNT];
} ReaperStudioSpatialManifest;

typedef struct ReaperStudioSpatialRenderer ReaperStudioSpatialRenderer;

typedef struct {
    double time_seconds;
    double pointer_x;
    double pointer_y;
    int window_focused;
    int reduced_motion;
    int show_project_tree;
    int show_inspector;
} ReaperStudioSpatialFrame;

typedef enum {
    REAPER_STUDIO_SPATIAL_RENDER_OK = 0,
    REAPER_STUDIO_SPATIAL_RENDER_INVALID_ARGUMENT,
    REAPER_STUDIO_SPATIAL_RENDER_OUT_OF_MEMORY,
    REAPER_STUDIO_SPATIAL_RENDER_MESH_FAILED
} ReaperStudioSpatialRenderResult;

/* A deliberately small data-only Reaper source subset is read from the embedded
 * .rpr manifest. Parsing is strict, bounded and failure-atomic. */
void reaper_studio_spatial_manifest_default(ReaperStudioSpatialManifest *manifest);
int reaper_studio_spatial_manifest_validate(const ReaperStudioSpatialManifest *manifest);
int reaper_studio_spatial_manifest_parse(const char *source, size_t source_length,
                                          ReaperStudioSpatialManifest *out_manifest);

/* The renderer is a bounded C17 software rasterizer. It creates real extruded
 * meshes through the shared Reaper spatial geometry core and shades them into
 * a caller-independent BGRA-compatible pixel surface. */
ReaperStudioSpatialRenderResult reaper_studio_spatial_renderer_create(
    uint32_t width, uint32_t height, ReaperStudioSpatialRenderer **out_renderer);
void reaper_studio_spatial_renderer_destroy(ReaperStudioSpatialRenderer *renderer);
ReaperStudioSpatialRenderResult reaper_studio_spatial_renderer_set_manifest(
    ReaperStudioSpatialRenderer *renderer, const ReaperStudioSpatialManifest *manifest);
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
