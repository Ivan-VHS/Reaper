#include "reaper/vector_canvas.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test_vector_scene_renders_curves_gradients_and_transforms(void)
{
    ReaperVectorScene *scene = NULL;
    ReaperVectorGradientStop stops[] = {
        { 0.0, { 16U, 20U, 24U, 255U } },
        { 0.55, { 196U, 154U, 56U, 240U } },
        { 1.0, { 248U, 238U, 196U, 255U } }
    };
    ReaperVectorGradientDesc gradient = {
        "panel", REAPER_VECTOR_GRADIENT_LINEAR,
        0.0, 0.0, 320.0, 180.0, stops, 3U
    };
    ReaperVectorPathCommand back_commands[] = {
        { REAPER_VECTOR_MOVE_TO, 0.0, 0.0, 0.0, 0.0, 16.0, 16.0 },
        { REAPER_VECTOR_CUBIC_TO, 48.0, 0.0, 272.0, 0.0, 304.0, 16.0 },
        { REAPER_VECTOR_LINE_TO, 0.0, 0.0, 0.0, 0.0, 304.0, 164.0 },
        { REAPER_VECTOR_QUAD_TO, 304.0, 176.0, 0.0, 0.0, 16.0, 164.0 },
        { REAPER_VECTOR_CLOSE, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 }
    };
    ReaperVectorPathCommand front_commands[] = {
        { REAPER_VECTOR_MOVE_TO, 0.0, 0.0, 0.0, 0.0, 40.0, 40.0 },
        { REAPER_VECTOR_LINE_TO, 0.0, 0.0, 0.0, 0.0, 120.0, 40.0 },
        { REAPER_VECTOR_LINE_TO, 0.0, 0.0, 0.0, 0.0, 80.0, 120.0 },
        { REAPER_VECTOR_CLOSE, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 }
    };
    double transform[] = { 1.0, 0.0, 0.0, 1.0, 12.0, 8.0 };
    ReaperVectorPathDesc back = {
        "backdrop", 0, back_commands, 5U, NULL,
        1, { 255U, 255U, 255U, 255U }, "panel",
        1, { 12U, 16U, 20U, 255U }, 2.0, 1.0
    };
    ReaperVectorPathDesc front = {
        "accent", 10, front_commands, 4U, transform,
        0, { 0U, 0U, 0U, 0U }, NULL,
        1, { 255U, 255U, 255U, 220U }, 3.0, 0.85
    };
    size_t required = 0U;
    char *svg;

    assert(reaper_vector_scene_create(320.0, 180.0, 4U, 32U, 2U, &scene) == REAPER_VECTOR_OK);
    assert(reaper_vector_scene_add_gradient(scene, &gradient) == REAPER_VECTOR_OK);
    assert(reaper_vector_scene_add_gradient(scene, &gradient) == REAPER_VECTOR_DUPLICATE_ID);
    assert(reaper_vector_scene_add_path(scene, &front) == REAPER_VECTOR_OK);
    assert(reaper_vector_scene_add_path(scene, &back) == REAPER_VECTOR_OK);
    assert(reaper_vector_scene_path_count(scene) == 2U);
    assert(reaper_vector_scene_command_count(scene) == 9U);
    assert(reaper_vector_scene_gradient_count(scene) == 1U);

    assert(reaper_vector_scene_render_svg(scene, NULL, 0U, &required) ==
           REAPER_VECTOR_BUFFER_TOO_SMALL);
    assert(required > 256U);
    svg = (char *)malloc(required + 1U);
    assert(svg != NULL);
    assert(reaper_vector_scene_render_svg(scene, svg, required + 1U, &required) ==
           REAPER_VECTOR_OK);
    assert(strstr(svg, "<linearGradient id=\"gradient-panel\"") != NULL);
    assert(strstr(svg, "C 48.000 0.000 272.000 0.000 304.000 16.000") != NULL);
    assert(strstr(svg, "Q 304.000 176.000 16.000 164.000") != NULL);
    assert(strstr(svg, "transform=\"matrix(1.000 0.000 0.000 1.000 12.000 8.000)\"") != NULL);
    assert(strstr(svg, "id=\"backdrop\"") < strstr(svg, "id=\"accent\""));
    assert(svg[required] == '\0');
    free(svg);
    reaper_vector_scene_destroy(scene);
}

static void test_malformed_paths_and_small_output_fail_closed(void)
{
    ReaperVectorScene *scene = NULL;
    ReaperVectorPathCommand invalid_commands[] = {
        { REAPER_VECTOR_LINE_TO, 0.0, 0.0, 0.0, 0.0, 8.0, 8.0 },
        { REAPER_VECTOR_CLOSE, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 }
    };
    ReaperVectorPathCommand valid_commands[] = {
        { REAPER_VECTOR_MOVE_TO, 0.0, 0.0, 0.0, 0.0, 1.0, 1.0 },
        { REAPER_VECTOR_LINE_TO, 0.0, 0.0, 0.0, 0.0, 9.0, 9.0 }
    };
    ReaperVectorPathDesc path = {
        "bad", 0, invalid_commands, 2U, NULL,
        1, { 1U, 2U, 3U, 255U }, NULL,
        0, { 0U, 0U, 0U, 0U }, 0.0, 1.0
    };
    char tiny[8] = {0};

    assert(reaper_vector_scene_create(100.0, 100.0, 1U, 4U, 0U, &scene) == REAPER_VECTOR_OK);
    assert(reaper_vector_scene_add_path(scene, &path) == REAPER_VECTOR_INVALID_ARGUMENT);
    path.id = "valid";
    path.commands = valid_commands;
    assert(reaper_vector_scene_add_path(scene, &path) == REAPER_VECTOR_OK);
    assert(reaper_vector_scene_render_svg(scene, tiny, sizeof tiny, &(size_t){0U}) ==
           REAPER_VECTOR_BUFFER_TOO_SMALL);
    assert(tiny[0] == '\0');
    path.id = "valid";
    assert(reaper_vector_scene_add_path(scene, &path) == REAPER_VECTOR_CAPACITY_EXCEEDED);
    reaper_vector_scene_destroy(scene);
}

int main(void)
{
    test_vector_scene_renders_curves_gradients_and_transforms();
    test_malformed_paths_and_small_output_fail_closed();
    (void)puts("Reaper vector canvas tests passed.");
    return 0;
}
