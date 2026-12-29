#include "reaper/ui_spatial.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_bevelled_rounded_rectangle(void) {
    ReaperUiSpatialRoundedRectDesc description = {48.0f, 48.0f, 6.0f, 8.0f, 2.0f, 6u};
    ReaperUiSpatialVertex vertices[REAPER_UI_SPATIAL_MAX_VERTICES];
    uint32_t indices[REAPER_UI_SPATIAL_MAX_INDICES];
    ReaperUiSpatialMesh mesh = {vertices, REAPER_UI_SPATIAL_MAX_VERTICES, 7u,
                                indices, REAPER_UI_SPATIAL_MAX_INDICES, 9u};
    size_t i;

    assert(reaper_ui_spatial_rounded_rect_mesh(&description, &mesh) == REAPER_UI_SPATIAL_OK);
    assert(mesh.vertex_count == 6u * 28u + 2u * 29u);
    assert(mesh.index_count == 3u * 28u * 6u + 2u * 28u * 3u);
    assert(mesh.vertices[2u * 28u].normal.z == 0.0f);
    assert(mesh.vertices[4u * 28u].normal.z > 0.0f);
    for (i = 0u; i < mesh.vertex_count; ++i) {
        const ReaperUiSpatialVertex *vertex = &mesh.vertices[i];
        const float normal_length = sqrtf(vertex->normal.x * vertex->normal.x +
                                          vertex->normal.y * vertex->normal.y +
                                          vertex->normal.z * vertex->normal.z);
        assert(isfinite(vertex->position.x));
        assert(isfinite(vertex->position.y));
        assert(isfinite(vertex->position.z));
        assert(fabsf(normal_length - 1.0f) < 0.0005f);
    }
    for (i = 0u; i < mesh.index_count; ++i) assert(mesh.indices[i] < mesh.vertex_count);
    assert(mesh.vertices[mesh.vertex_count - 1u].normal.z == 1.0f);
}

static void test_flat_extrusion_and_buffer_failures(void) {
    ReaperUiSpatialRoundedRectDesc description = {100.0f, 40.0f, 3.0f, 5.0f, 0.0f, 4u};
    ReaperUiSpatialVertex vertices[REAPER_UI_SPATIAL_MAX_VERTICES];
    uint32_t indices[REAPER_UI_SPATIAL_MAX_INDICES];
    ReaperUiSpatialMesh mesh = {vertices, 1u, 17u, indices, 1u, 19u};

    assert(reaper_ui_spatial_rounded_rect_mesh(&description, &mesh) == REAPER_UI_SPATIAL_BUFFER_TOO_SMALL);
    assert(mesh.vertex_count == 17u && mesh.index_count == 19u);
    mesh.vertex_capacity = REAPER_UI_SPATIAL_MAX_VERTICES;
    mesh.index_capacity = REAPER_UI_SPATIAL_MAX_INDICES;
    assert(reaper_ui_spatial_rounded_rect_mesh(&description, &mesh) == REAPER_UI_SPATIAL_OK);
    assert(mesh.vertex_count == 2u * 20u + 2u * 21u);
    assert(mesh.index_count == 2u * 20u * 6u);

    description.bevel = 3.0f;
    description.depth = 4.0f;
    assert(reaper_ui_spatial_rounded_rect_mesh(&description, &mesh) == REAPER_UI_SPATIAL_INVALID_ARGUMENT);
}

static void test_half_depth_bevel_meets_without_degenerate_wall(void) {
    ReaperUiSpatialRoundedRectDesc description = {48.0f, 48.0f, 4.0f, 8.0f, 2.0f, 6u};
    ReaperUiSpatialVertex vertices[REAPER_UI_SPATIAL_MAX_VERTICES];
    uint32_t indices[REAPER_UI_SPATIAL_MAX_INDICES];
    ReaperUiSpatialMesh mesh = {vertices, REAPER_UI_SPATIAL_MAX_VERTICES, 0u,
                                indices, REAPER_UI_SPATIAL_MAX_INDICES, 0u};
    const size_t point_count = 28u;
    size_t i;

    assert(reaper_ui_spatial_rounded_rect_mesh(&description, &mesh) == REAPER_UI_SPATIAL_OK);
    assert(mesh.vertex_count == 4u * point_count + 2u * (point_count + 1u));
    assert(mesh.index_count == 2u * point_count * 6u + 2u * point_count * 3u);
    assert(fabsf(mesh.vertices[point_count].position.z - 2.0f) < 0.0001f);
    assert(fabsf(mesh.vertices[2u * point_count].position.z - 2.0f) < 0.0001f);
    assert(fabsf(mesh.vertices[3u * point_count].position.z - 4.0f) < 0.0001f);
    assert(mesh.vertices[0u].normal.z < 0.0f);
    assert(mesh.vertices[2u * point_count].normal.z > 0.0f);
    for (i = 0u; i < mesh.index_count; ++i) assert(mesh.indices[i] < mesh.vertex_count);
}

static void test_material_contract(void) {
    ReaperUiSpatialMaterial material;
    memset(&material, 0, sizeof material);
    material.albedo[0] = 0.77f;
    material.albedo[1] = 0.63f;
    material.albedo[2] = 0.35f;
    material.metallic = 0.95f;
    material.roughness = 0.25f;
    material.ambient_occlusion = 1.0f;
    assert(reaper_ui_spatial_material_validate(&material) == REAPER_UI_SPATIAL_OK);
    material.roughness = 0.01f;
    assert(reaper_ui_spatial_material_validate(&material) == REAPER_UI_SPATIAL_INVALID_ARGUMENT);
    material.roughness = 0.25f;
    material.emissive[1] = 17.0f;
    assert(reaper_ui_spatial_material_validate(&material) == REAPER_UI_SPATIAL_INVALID_ARGUMENT);
}

static void test_light_and_environment_contracts(void) {
    ReaperUiSpatialDirectionalLight light = {{-0.5f, -0.7f, -0.5f},
                                               {1.0f, 0.96f, 0.9f}, 1.2f,
                                               REAPER_UI_SPATIAL_SHADOW_VSM};
    ReaperUiSpatialEnvironment environment = {0.3f, 1.0f, 7u};
    assert(reaper_ui_spatial_light_validate(&light) == REAPER_UI_SPATIAL_OK);
    assert(reaper_ui_spatial_environment_validate(&environment) == REAPER_UI_SPATIAL_OK);
    light.direction[0] = 0.0f;
    light.direction[1] = 0.0f;
    light.direction[2] = 0.0f;
    assert(reaper_ui_spatial_light_validate(&light) == REAPER_UI_SPATIAL_INVALID_ARGUMENT);
    light.direction[0] = -0.5f;
    light.shadow_mode = (ReaperUiSpatialShadowMode)99;
    assert(reaper_ui_spatial_light_validate(&light) == REAPER_UI_SPATIAL_INVALID_ARGUMENT);
    environment.ambient_intensity = 5.0f;
    assert(reaper_ui_spatial_environment_validate(&environment) == REAPER_UI_SPATIAL_INVALID_ARGUMENT);
}

static void test_capability_fallbacks(void) {
    ReaperUiSpatialCapabilities capabilities = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    ReaperUiSpatialPlan plan;
    assert(reaper_ui_spatial_plan(&capabilities, &plan) == REAPER_UI_SPATIAL_OK);
    assert(plan.render_mode == REAPER_UI_SPATIAL_RENDER_VULKAN_PBR);
    assert(plan.shadow_mode == REAPER_UI_SPATIAL_SHADOW_RAY_TRACED);
    assert(plan.text_mode == REAPER_UI_SPATIAL_TEXT_MSDF);
    assert(plan.compute_animation == 1 && plan.hdr_composite == 1);

    capabilities.ray_tracing_pipeline = 0;
    assert(reaper_ui_spatial_plan(&capabilities, &plan) == REAPER_UI_SPATIAL_OK);
    assert(plan.shadow_mode == REAPER_UI_SPATIAL_SHADOW_VSM);
    capabilities.variance_shadow_maps = 0;
    assert(reaper_ui_spatial_plan(&capabilities, &plan) == REAPER_UI_SPATIAL_OK);
    assert(plan.shadow_mode == REAPER_UI_SPATIAL_SHADOW_PCF);

    capabilities.vulkan_13 = 0;
    capabilities.percentage_closer_filtering = 0;
    assert(reaper_ui_spatial_plan(&capabilities, &plan) == REAPER_UI_SPATIAL_OK);
    assert(plan.render_mode == REAPER_UI_SPATIAL_RENDER_NATIVE_FALLBACK);
    assert(plan.shadow_mode == REAPER_UI_SPATIAL_SHADOW_NONE);
    assert((plan.degraded_features & REAPER_UI_SPATIAL_DEGRADED_NO_VULKAN) != 0u);
    assert(plan.compute_animation == 0 && plan.hdr_composite == 0);

    capabilities.sdf_text = 0;
    capabilities.msdf_text = 0;
    assert(reaper_ui_spatial_plan(&capabilities, &plan) == REAPER_UI_SPATIAL_OK);
    assert(plan.text_mode == REAPER_UI_SPATIAL_TEXT_NATIVE);
    capabilities.hdr_composite = 2;
    assert(reaper_ui_spatial_plan(&capabilities, &plan) == REAPER_UI_SPATIAL_CAPABILITY_INVALID);
}

int main(void) {
    test_bevelled_rounded_rectangle();
    test_flat_extrusion_and_buffer_failures();
    test_half_depth_bevel_meets_without_degenerate_wall();
    test_material_contract();
    test_light_and_environment_contracts();
    test_capability_fallbacks();
    puts("Reaper spatial UI v1: all tests passed");
    return 0;
}
