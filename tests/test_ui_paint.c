#include "reaper/ui_paint.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static ReaperPaintStyle base_style(void) {
    ReaperPaintStyle style;
    memset(&style, 0, sizeof style);
    style.fill.kind = REAPER_PAINT_SOLID;
    style.fill.solid = (ReaperPaintColor){24u, 24u, 24u, 255u};
    style.stroke = (ReaperPaintColor){255u, 230u, 0u, 255u};
    style.stroke_width = 1.5;
    style.opacity = 1.0;
    style.line_cap = REAPER_PAINT_CAP_ROUND;
    style.line_join = REAPER_PAINT_JOIN_ROUND;
    style.blend_mode = REAPER_PAINT_BLEND_NORMAL;
    return style;
}

static void test_advanced_vector_scene(void) {
    ReaperPaintScene *scene = NULL;
    ReaperPaintNodeDesc card;
    ReaperPaintNodeDesc path_node;
    ReaperPaintNodeDesc orb;
    ReaperPaintNodeDesc label;
    ReaperPaintPathCommand path[] = {
        {REAPER_PAINT_PATH_MOVE, 0.0, 40.0, 0.0, 0.0, 0.0, 0.0},
        {REAPER_PAINT_PATH_CUBIC, 20.0, 0.0, 55.0, 80.0, 90.0, 32.0},
        {REAPER_PAINT_PATH_QUAD, 110.0, 0.0, 132.0, 42.0, 0.0, 0.0},
        {REAPER_PAINT_PATH_CLOSE, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0}
    };
    uint32_t id = 0u;
    char *svg = (char *)malloc(131072u);
    size_t svg_bytes = 0u;
    assert(svg != NULL);
    assert(reaper_paint_scene_create(640.0, 360.0, 8u, &scene) == REAPER_PAINT_OK);

    memset(&card, 0, sizeof card);
    card.kind = REAPER_PAINT_ROUNDED_RECT;
    card.x = 32.0; card.y = 32.0; card.width = 420.0; card.height = 250.0;
    card.corner_radius = 24.0;
    card.style = base_style();
    card.style.fill.kind = REAPER_PAINT_LINEAR_GRADIENT;
    card.style.fill.stop_count = 3u;
    card.style.fill.stops[0] = (ReaperPaintGradientStop){0.0, {16u, 18u, 22u, 255u}};
    card.style.fill.stops[1] = (ReaperPaintGradientStop){0.55, {45u, 50u, 58u, 255u}};
    card.style.fill.stops[2] = (ReaperPaintGradientStop){1.0, {20u, 22u, 28u, 255u}};
    card.style.fill.x1 = 32.0; card.style.fill.y1 = 32.0;
    card.style.fill.x2 = 452.0; card.style.fill.y2 = 282.0;
    card.style.shadow.enabled = 1;
    card.style.shadow.color = (ReaperPaintColor){0u, 0u, 0u, 170u};
    card.style.shadow.offset_x = 0.0; card.style.shadow.offset_y = 12.0;
    card.style.shadow.blur_radius = 18.0;
    card.clip = (ReaperPaintClip){1, 24.0, 24.0, 440.0, 270.0};
    card.transform = (ReaperPaintTransform){1, 1.0, 0.0, 0.0, 1.0, 0.0, 0.0};
    assert(reaper_paint_scene_add_node(scene, &card, &id) == REAPER_PAINT_OK && id == 1u);

    memset(&path_node, 0, sizeof path_node);
    path_node.kind = REAPER_PAINT_PATH;
    path_node.x = 80.0; path_node.y = 80.0; path_node.width = 132.0; path_node.height = 80.0;
    path_node.style = base_style();
    path_node.style.fill.solid = (ReaperPaintColor){255u, 230u, 0u, 50u};
    path_node.style.stroke = (ReaperPaintColor){255u, 230u, 0u, 255u};
    path_node.style.dash_count = 2u;
    path_node.style.dash[0] = 6.0; path_node.style.dash[1] = 3.0;
    path_node.style.blend_mode = REAPER_PAINT_BLEND_SCREEN;
    path_node.path = path; path_node.path_count = sizeof path / sizeof path[0];
    assert(reaper_paint_scene_add_node(scene, &path_node, &id) == REAPER_PAINT_OK);

    memset(&orb, 0, sizeof orb);
    orb.kind = REAPER_PAINT_ELLIPSE;
    orb.x = 350.0; orb.y = 86.0; orb.width = 92.0; orb.height = 92.0;
    orb.style = base_style();
    orb.style.fill.kind = REAPER_PAINT_RADIAL_GRADIENT;
    orb.style.fill.x1 = 380.0; orb.style.fill.y1 = 112.0; orb.style.fill.radius = 56.0;
    orb.style.fill.stop_count = 2u;
    orb.style.fill.stops[0] = (ReaperPaintGradientStop){0.0, {255u, 255u, 255u, 255u}};
    orb.style.fill.stops[1] = (ReaperPaintGradientStop){1.0, {255u, 180u, 0u, 0u}};
    orb.style.stroke = (ReaperPaintColor){255u, 230u, 0u, 220u};
    assert(reaper_paint_scene_add_node(scene, &orb, &id) == REAPER_PAINT_OK);

    memset(&label, 0, sizeof label);
    label.kind = REAPER_PAINT_TEXT;
    label.x = 64.0; label.y = 210.0; label.width = 320.0; label.height = 40.0;
    label.text = "\xD0\xA1\xD0\xBB\xD0\xBE\xD0\xB6\xD0\xBD\xD1\x8B\xD0\xB9 \x3C\xD0\xB4\xD0\xB8\xD0\xB7\xD0\xB0\xD0\xB9\xD0\xBD\x3E \x26 \x22paint\x22";
    label.font_family = "Inter & Display";
    label.font_size = 26.0; label.font_weight = 700u; label.text_align = 0;
    label.style = base_style();
    label.style.fill.solid = (ReaperPaintColor){255u, 255u, 255u, 255u};
    label.style.stroke = (ReaperPaintColor){0u, 0u, 0u, 0u};
    assert(reaper_paint_scene_add_node(scene, &label, &id) == REAPER_PAINT_OK);

    assert(reaper_paint_scene_node_count(scene) == 4u);
    assert(reaper_paint_scene_render_svg(scene, svg, 131072u, &svg_bytes) == REAPER_PAINT_OK);
    assert(svg_bytes > 0u);
    assert(strstr(svg, "<linearGradient") != NULL);
    assert(strstr(svg, "<radialGradient") != NULL);
    assert(strstr(svg, "<feGaussianBlur") != NULL);
    assert(strstr(svg, "<clipPath") != NULL);
    assert(strstr(svg, "matrix(1.000000") != NULL);
    assert(strstr(svg, "matrix(1.000000 0.000000 0.000000 1.000000 80.000000 80.000000)") != NULL);
    assert(strstr(svg, "stroke-dasharray=\"6.000,3.000\"") != NULL);
    assert(strstr(svg, "mix-blend-mode:screen") != NULL);
    assert(strstr(svg, "C20.000 0.000 55.000 80.000 90.000 32.000") != NULL);
    assert(strstr(svg, "\xD0\xA1\xD0\xBB\xD0\xBE\xD0\xB6\xD0\xBD\xD1\x8B\xD0\xB9 &lt;\xD0\xB4\xD0\xB8\xD0\xB7\xD0\xB0\xD0\xB9\xD0\xBD&gt; &amp; &quot;paint&quot;") != NULL);
    assert(strstr(svg, "font-family=\"Inter &amp; Display\"") != NULL);

    assert(reaper_paint_scene_set_visible(scene, 2u, 0) == REAPER_PAINT_OK);
    assert(reaper_paint_scene_render_svg(scene, svg, 131072u, &svg_bytes) == REAPER_PAINT_OK);
    assert(strstr(svg, "<path") == NULL);

    free(svg);
    reaper_paint_scene_destroy(scene);
}

static void test_validation_and_bounds(void) {
    ReaperPaintScene *scene = NULL;
    ReaperPaintNodeDesc desc;
    uint32_t id = 0u;
    size_t bytes = 0u;
    char small[8];
    char output[4096];

    assert(reaper_paint_scene_create(100.0, 100.0, 1u, &scene) == REAPER_PAINT_OK);
    memset(&desc, 0, sizeof desc);
    desc.kind = REAPER_PAINT_RECT;
    desc.width = 20.0; desc.height = 20.0;
    desc.style = base_style();
    desc.style.fill.kind = REAPER_PAINT_LINEAR_GRADIENT;
    desc.style.fill.stop_count = 2u;
    desc.style.fill.stops[0] = (ReaperPaintGradientStop){0.8, {0u, 0u, 0u, 255u}};
    desc.style.fill.stops[1] = (ReaperPaintGradientStop){0.2, {255u, 255u, 255u, 255u}};
    desc.style.fill.x2 = 40.0;
    assert(reaper_paint_scene_add_node(scene, &desc, &id) == REAPER_PAINT_INVALID_ARGUMENT);
    assert(reaper_paint_scene_node_count(scene) == 0u);

    desc.style = base_style();
    assert(reaper_paint_scene_add_node(scene, &desc, &id) == REAPER_PAINT_OK);
    assert(reaper_paint_scene_add_node(scene, &desc, &id) == REAPER_PAINT_CAPACITY_EXCEEDED);
    assert(reaper_paint_scene_render_svg(scene, small, sizeof small, &bytes) == REAPER_PAINT_BUFFER_TOO_SMALL);
    assert(small[0] == '\0' && bytes == 0u);
    assert(reaper_paint_scene_render_svg(scene, output, sizeof output, &bytes) == REAPER_PAINT_OK);
    assert(bytes > 0u);
    assert(reaper_paint_scene_set_visible(scene, 0u, 1) == REAPER_PAINT_INVALID_ARGUMENT);
    assert(reaper_paint_scene_set_visible(scene, 1u, 2) == REAPER_PAINT_INVALID_ARGUMENT);
    reaper_paint_scene_destroy(scene);
}

int main(void) {
    test_advanced_vector_scene();
    test_validation_and_bounds();
    puts("Reaper UI paint v1 tests passed.");
    return 0;
}
