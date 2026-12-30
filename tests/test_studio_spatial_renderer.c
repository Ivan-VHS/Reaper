#include "reaper/studio_spatial_renderer.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_renderer_emits_a_spatial_frame(void) {
    ReaperStudioSpatialRenderer *renderer = NULL;
    ReaperStudioSpatialFrame frame = {1.25, 0.50, 0.50, 1, 0};
    const uint32_t *pixels;
    uint32_t first[320u * 180u];
    uint32_t width, height;
    size_t count, index;
    int different_from_black = 0;
    assert(reaper_studio_spatial_renderer_create(320u, 180u, &renderer) ==
           REAPER_STUDIO_SPATIAL_RENDER_OK);
    assert(renderer != NULL);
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
    ReaperStudioSpatialFrame frame = {2.0, 0.12, 0.20, 1, 0};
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
    ReaperStudioSpatialFrame frame = {1.0, 0.4, 0.6, 1, 1};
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

static void test_resize_and_fail_closed_inputs(void) {
    ReaperStudioSpatialRenderer *renderer = NULL;
    ReaperStudioSpatialFrame frame = {0.0, 0.5, 0.5, 1, 0};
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

int main(void) {
    test_renderer_emits_a_spatial_frame();
    test_pointer_parallax_changes_the_frame();
    test_reduced_motion_removes_ambient_motion();
    test_resize_and_fail_closed_inputs();
    puts("Clo Reaper spatial Studio renderer: all tests passed");
    return 0;
}
