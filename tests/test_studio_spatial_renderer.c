#include "reaper/studio_spatial_renderer.h"

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static int load_scene_manifest(const char *path, ReaperStudioSpatialManifest *manifest) {
    FILE *file;
    char *source;
    long file_size;
    size_t bytes_read;
    int valid;
    if (path == NULL || manifest == NULL) return 0;
    file = fopen(path, "rb");
    if (file == NULL) return 0;
    if (fseek(file, 0L, SEEK_END) != 0) { fclose(file); return 0; }
    file_size = ftell(file);
    if (file_size <= 0L || file_size > 65536L) { fclose(file); return 0; }
    if (fseek(file, 0L, SEEK_SET) != 0) { fclose(file); return 0; }
    source = (char *)malloc((size_t)file_size);
    if (source == NULL) { fclose(file); return 0; }
    bytes_read = fread(source, 1u, (size_t)file_size, file);
    if (ferror(file) != 0 || bytes_read != (size_t)file_size) {
        free(source);
        fclose(file);
        return 0;
    }
    fclose(file);
    valid = reaper_studio_spatial_manifest_parse(source, bytes_read, manifest);
    free(source);
    return valid;
}

static int test_manifest_parser_is_bounded_and_failure_atomic(const char *path,
                                                                ReaperStudioSpatialManifest *manifest) {
    static const char duplicate[] =
        "export make SCHEMA_VERSION := 1\n"
        "export make SCHEMA_VERSION := 1\n";
    ReaperStudioSpatialManifest preserved;
    reaper_studio_spatial_manifest_default(&preserved);
    assert(load_scene_manifest(path, manifest));
    assert(reaper_studio_spatial_manifest_validate(manifest));
    assert(manifest->schema_version == 1u);
    assert(manifest->camera_skew == 0.22f);
    assert(manifest->bloom_strength == 0.42f);
    assert(manifest->hover_emission == 0.12f);
    assert(manifest->hover_spring_mass == 1.0f);
    assert(manifest->hover_spring_stiffness == 260.0f);
    assert(manifest->hover_spring_damping == 28.0f);
    assert(manifest->materials[REAPER_STUDIO_SPATIAL_MATERIAL_GOLD].metallic == 0.88f);
    assert(!reaper_studio_spatial_manifest_parse(duplicate, sizeof duplicate - 1u, &preserved));
    assert(reaper_studio_spatial_manifest_validate(&preserved));
    assert(reaper_studio_spatial_manifest_parse(NULL, 1u, &preserved) == 0);
    return 1;
}

static void test_renderer_emits_a_spatial_frame(const ReaperStudioSpatialManifest *manifest) {
    ReaperStudioSpatialRenderer *renderer = NULL;
    ReaperStudioSpatialFrame frame = {1.25, 0.50, 0.50, 1, 0, 1, 1};
    const uint32_t *pixels;
    uint32_t first[320u * 180u];
    uint32_t width, height;
    size_t count, index;
    int different_from_black = 0;
    assert(reaper_studio_spatial_renderer_create(320u, 180u, &renderer) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(renderer != NULL);
    assert(reaper_studio_spatial_renderer_set_manifest(renderer, manifest) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(reaper_studio_spatial_renderer_render(renderer, &frame) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    pixels = reaper_studio_spatial_renderer_pixels(renderer);
    width = reaper_studio_spatial_renderer_width(renderer);
    height = reaper_studio_spatial_renderer_height(renderer);
    assert(pixels != NULL && width == 320u && height == 180u);
    count = (size_t)width * height;
    memcpy(first, pixels, count * sizeof *first);
    for (index = 0u; index < count; ++index) {
        assert((pixels[index] & 0xff000000u) == 0xff000000u);
        if ((pixels[index] & 0x00ffffffu) != 0u) different_from_black = 1;
    }
    assert(different_from_black);
    assert(reaper_studio_spatial_renderer_render(renderer, &frame) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(memcmp(first, reaper_studio_spatial_renderer_pixels(renderer),
                  count * sizeof *first) == 0);
    reaper_studio_spatial_renderer_destroy(renderer);
}

static void test_pointer_parallax_changes_the_frame(void) {
    ReaperStudioSpatialRenderer *renderer = NULL;
    ReaperStudioSpatialFrame frame = {2.0, 0.12, 0.20, 1, 0, 1, 1};
    uint32_t first[240u * 140u];
    size_t bytes = sizeof first;
    assert(reaper_studio_spatial_renderer_create(240u, 140u, &renderer) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(reaper_studio_spatial_renderer_render(renderer, &frame) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    memcpy(first, reaper_studio_spatial_renderer_pixels(renderer), bytes);
    frame.pointer_x = 0.88;
    frame.pointer_y = 0.82;
    assert(reaper_studio_spatial_renderer_render(renderer, &frame) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(memcmp(first, reaper_studio_spatial_renderer_pixels(renderer), bytes) != 0);
    reaper_studio_spatial_renderer_destroy(renderer);
}

static void test_reduced_motion_removes_ambient_motion(void) {
    ReaperStudioSpatialRenderer *renderer = NULL;
    ReaperStudioSpatialFrame frame = {1.0, 0.4, 0.6, 1, 1, 1, 1};
    uint32_t first[240u * 140u];
    size_t bytes = sizeof first;
    assert(reaper_studio_spatial_renderer_create(240u, 140u, &renderer) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(reaper_studio_spatial_renderer_render(renderer, &frame) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    memcpy(first, reaper_studio_spatial_renderer_pixels(renderer), bytes);
    frame.time_seconds = 8.0;
    assert(reaper_studio_spatial_renderer_render(renderer, &frame) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(memcmp(first, reaper_studio_spatial_renderer_pixels(renderer), bytes) == 0);
    reaper_studio_spatial_renderer_destroy(renderer);
}

static void test_hover_depth_uses_reaper_spring_dynamics(
    const ReaperStudioSpatialManifest *manifest) {
    ReaperStudioSpatialRenderer *renderer = NULL;
    ReaperStudioSpatialFrame frame = {1.0, 0.10, 0.10, 1, 0, 1, 1};
    uint32_t first[240u * 140u];
    const size_t bytes = sizeof first;
    assert(reaper_studio_spatial_renderer_create(240u, 140u, &renderer) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(reaper_studio_spatial_renderer_set_manifest(renderer, manifest) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(reaper_studio_spatial_renderer_render(renderer, &frame) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    memcpy(first, reaper_studio_spatial_renderer_pixels(renderer), bytes);
    frame.time_seconds = 1.05;
    assert(reaper_studio_spatial_renderer_render(renderer, &frame) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(memcmp(first, reaper_studio_spatial_renderer_pixels(renderer), bytes) != 0);
    memcpy(first, reaper_studio_spatial_renderer_pixels(renderer), bytes);
    frame.time_seconds = 1.10;
    frame.reduced_motion = 1;
    assert(reaper_studio_spatial_renderer_render(renderer, &frame) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(memcmp(first, reaper_studio_spatial_renderer_pixels(renderer), bytes) != 0);
    reaper_studio_spatial_renderer_destroy(renderer);
}

static void test_responsive_pane_visibility_changes_scene(void) {
    ReaperStudioSpatialRenderer *renderer = NULL;
    ReaperStudioSpatialFrame frame = {1.0, 0.5, 0.5, 1, 0, 1, 1};
    uint32_t first[320u * 180u];
    const size_t bytes = sizeof first;
    assert(reaper_studio_spatial_renderer_create(320u, 180u, &renderer) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(reaper_studio_spatial_renderer_render(renderer, &frame) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    memcpy(first, reaper_studio_spatial_renderer_pixels(renderer), bytes);
    frame.show_project_tree = 0;
    frame.show_inspector = 0;
    assert(reaper_studio_spatial_renderer_render(renderer, &frame) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(memcmp(first, reaper_studio_spatial_renderer_pixels(renderer), bytes) != 0);
    reaper_studio_spatial_renderer_destroy(renderer);
}

static void test_resize_and_fail_closed_inputs(void) {
    ReaperStudioSpatialRenderer *renderer = NULL;
    ReaperStudioSpatialFrame frame = {0.0, 0.5, 0.5, 1, 0, 1, 1};
    assert(reaper_studio_spatial_renderer_create(160u, 90u, &renderer) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(reaper_studio_spatial_renderer_resize(renderer, 200u, 110u) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(reaper_studio_spatial_renderer_width(renderer) == 200u);
    assert(reaper_studio_spatial_renderer_height(renderer) == 110u);
    assert(reaper_studio_spatial_renderer_resize(renderer, 0u, 110u) ==
           REAPER_STUDIO_SPATIAL_RENDER_INVALID_ARGUMENT);
    assert(reaper_studio_spatial_renderer_resize(renderer,
           REAPER_STUDIO_SPATIAL_RENDERER_MAX_EDGE + 1u, 10u) ==
           REAPER_STUDIO_SPATIAL_RENDER_INVALID_ARGUMENT);
    frame.pointer_x = 1.5;
    assert(reaper_studio_spatial_renderer_render(renderer, &frame) ==
           REAPER_STUDIO_SPATIAL_RENDER_INVALID_ARGUMENT);
    assert(strcmp(reaper_studio_spatial_renderer_result_name(
           REAPER_STUDIO_SPATIAL_RENDER_MESH_FAILED), "mesh-generation-failed") == 0);
    reaper_studio_spatial_renderer_destroy(renderer);
}

int main(int argc, char **argv) {
    ReaperStudioSpatialManifest manifest;
    assert(argc == 2);
    assert(test_manifest_parser_is_bounded_and_failure_atomic(argv[1], &manifest));
    test_renderer_emits_a_spatial_frame(&manifest);
    test_hover_depth_uses_reaper_spring_dynamics(&manifest);
    test_responsive_pane_visibility_changes_scene();
    test_pointer_parallax_changes_the_frame();
    test_reduced_motion_removes_ambient_motion();
    test_resize_and_fail_closed_inputs();
    puts("Clo Reaper spatial Studio renderer: all tests passed");
    return 0;
}
