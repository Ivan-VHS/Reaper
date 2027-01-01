#ifndef REAPER_UI_SPATIAL_H
#define REAPER_UI_SPATIAL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_UI_SPATIAL_ABI_V1 1u
#define REAPER_UI_SPATIAL_MAX_CORNER_SEGMENTS 32u
#define REAPER_UI_SPATIAL_MAX_VERTICES 1058u
#define REAPER_UI_SPATIAL_MAX_INDICES 3168u
#define REAPER_UI_SPATIAL_FLOAT_MAX 100000.0f

typedef enum {
    REAPER_UI_SPATIAL_OK = 0,
    REAPER_UI_SPATIAL_INVALID_ARGUMENT,
    REAPER_UI_SPATIAL_BUFFER_TOO_SMALL,
    REAPER_UI_SPATIAL_CAPABILITY_INVALID
} ReaperUiSpatialResult;

typedef struct {
    float x;
    float y;
    float z;
} ReaperUiSpatialVec3;

typedef struct {
    ReaperUiSpatialVec3 position;
    ReaperUiSpatialVec3 normal;
    float tangent[4];
    float uv[2];
    uint32_t material_slot;
} ReaperUiSpatialVertex;

typedef struct {
    float width;
    float height;
    float depth;
    float corner_radius;
    float bevel;
    uint32_t corner_segments;
} ReaperUiSpatialRoundedRectDesc;

typedef struct {
    ReaperUiSpatialVertex *vertices;
    size_t vertex_capacity;
    size_t vertex_count;
    uint32_t *indices;
    size_t index_capacity;
    size_t index_count;
} ReaperUiSpatialMesh;

typedef struct {
    float albedo[3];
    float metallic;
    float roughness;
    float ambient_occlusion;
    float emissive[3];
    uint32_t normal_texture_id;
    uint32_t ao_texture_id;
} ReaperUiSpatialMaterial;

typedef enum {
    REAPER_UI_SPATIAL_RENDER_NATIVE_FALLBACK = 0,
    REAPER_UI_SPATIAL_RENDER_VULKAN_PBR = 1
} ReaperUiSpatialRenderMode;

typedef enum {
    REAPER_UI_SPATIAL_SHADOW_NONE = 0,
    REAPER_UI_SPATIAL_SHADOW_PCF = 1,
    REAPER_UI_SPATIAL_SHADOW_VSM = 2,
    REAPER_UI_SPATIAL_SHADOW_RAY_TRACED = 3
} ReaperUiSpatialShadowMode;

typedef enum {
    REAPER_UI_SPATIAL_TEXT_NATIVE = 0,
    REAPER_UI_SPATIAL_TEXT_SDF = 1,
    REAPER_UI_SPATIAL_TEXT_MSDF = 2
} ReaperUiSpatialTextMode;

typedef struct {
    float direction[3];
    float color[3];
    float intensity;
    ReaperUiSpatialShadowMode shadow_mode;
} ReaperUiSpatialDirectionalLight;

typedef struct {
    float ambient_intensity;
    float exposure;
    uint32_t ibl_probe_id;
} ReaperUiSpatialEnvironment;

typedef struct {
    int vulkan_13;
    int descriptor_indexing;
    int image_based_lighting;
    int ray_tracing_pipeline;
    int variance_shadow_maps;
    int percentage_closer_filtering;
    int sdf_text;
    int msdf_text;
    int compute_animation;
    int hdr_composite;
} ReaperUiSpatialCapabilities;

typedef struct {
    ReaperUiSpatialRenderMode render_mode;
    ReaperUiSpatialShadowMode shadow_mode;
    ReaperUiSpatialTextMode text_mode;
    int compute_animation;
    int hdr_composite;
    uint32_t degraded_features;
} ReaperUiSpatialPlan;

enum {
    REAPER_UI_SPATIAL_DEGRADED_NO_VULKAN = 1u << 0,
    REAPER_UI_SPATIAL_DEGRADED_NO_IBL = 1u << 1,
    REAPER_UI_SPATIAL_DEGRADED_NO_BINDLESS = 1u << 2,
    REAPER_UI_SPATIAL_DEGRADED_NO_SHADOWS = 1u << 3,
    REAPER_UI_SPATIAL_DEGRADED_NO_SDF = 1u << 4,
    REAPER_UI_SPATIAL_DEGRADED_CPU_ANIMATION = 1u << 5,
    REAPER_UI_SPATIAL_DEGRADED_NO_HDR = 1u << 6
};

/* Caller owns buffers; counts are committed only after successful generation. */
ReaperUiSpatialResult reaper_ui_spatial_rounded_rect_mesh(
    const ReaperUiSpatialRoundedRectDesc *description,
    ReaperUiSpatialMesh *mesh);

/* Albedo/emissive are linear RGB; roughness must be in [0.04, 1]. */
ReaperUiSpatialResult reaper_ui_spatial_material_validate(
    const ReaperUiSpatialMaterial *material);

ReaperUiSpatialResult reaper_ui_spatial_light_validate(
    const ReaperUiSpatialDirectionalLight *light);
ReaperUiSpatialResult reaper_ui_spatial_environment_validate(
    const ReaperUiSpatialEnvironment *environment);

/* Selects capabilities only; it does not create GPU resources or submit frames. */
ReaperUiSpatialResult reaper_ui_spatial_plan(
    const ReaperUiSpatialCapabilities *capabilities,
    ReaperUiSpatialPlan *plan);

const char *reaper_ui_spatial_result_name(ReaperUiSpatialResult result);

#ifdef __cplusplus
}
#endif
#endif
