#include "reaper/ui_filters.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_blur_and_matrix(void) {
    uint8_t pixels[9u * 9u * 4u] = {0};
    uint8_t output[9u * 9u * 4u] = {0};
    ReaperUiRgba8Surface source = {9u, 9u, 36u, pixels};
    ReaperUiRgba8Surface destination = {9u, 9u, 36u, output};
    ReaperUiFilterGraph graph;
    ReaperUiFilterPrimitive blur;
    ReaperUiFilterPrimitive matrix;
    size_t center = (4u * 9u + 4u) * 4u;
    pixels[center] = 255u; pixels[center + 3u] = 255u;
    reaper_ui_filter_graph_init(&graph);
    memset(&blur, 0, sizeof blur);
    blur.kind = REAPER_UI_FILTER_GAUSSIAN_BLUR;
    blur.input_a = -1; blur.input_b = -1;
    blur.parameters.blur.sigma_x = 1.0; blur.parameters.blur.sigma_y = 1.0;
    assert(reaper_ui_filter_graph_add(&graph, &blur) == REAPER_UI_FILTER_OK);
    memset(&matrix, 0, sizeof matrix);
    matrix.kind = REAPER_UI_FILTER_COLOR_MATRIX;
    matrix.input_a = 0; matrix.input_b = -1;
    matrix.parameters.color_matrix.values[0] = 1.0;
    matrix.parameters.color_matrix.values[6] = 1.0;
    matrix.parameters.color_matrix.values[12] = 1.0;
    matrix.parameters.color_matrix.values[18] = 1.0;
    assert(reaper_ui_filter_graph_add(&graph, &matrix) == REAPER_UI_FILTER_OK);
    assert(reaper_ui_filter_graph_apply(&graph, &source, &destination) == REAPER_UI_FILTER_OK);
    assert(output[center] > 0u && output[center] < 255u);
    assert(output[center + 3u] > 0u);
}

static void test_mask_and_bounds(void) {
    uint8_t first[4] = {255u, 128u, 64u, 0u};
    uint8_t second[4] = {0u, 128u, 255u, 255u};
    assert(reaper_ui_filter_mask_combine(first, second, 4u, 1u) == REAPER_UI_FILTER_OK);
    assert(first[0] == 0u && first[1] > 0u && first[2] > 0u && first[3] == 0u);
    assert(reaper_ui_filter_mask_combine(first, second, 4u, 9u) == REAPER_UI_FILTER_INVALID_ARGUMENT);
}

int main(void) {
    test_blur_and_matrix();
    test_mask_and_bounds();
    puts("Reaper UI filter tests passed.");
    return 0;
}
