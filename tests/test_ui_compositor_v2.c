#include "reaper/ui_compositor_v2.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    size_t begins;
    size_t draws;
    size_t ends;
    size_t gradient_nodes;
    size_t path_nodes;
    size_t clipped_nodes;
    uint32_t last_node_id;
    double last_opacity;
    double last_transform_x;
    double last_clip_x;
    double last_clip_y;
    int fail_draw;
} RenderProbe;

static ReaperUiNodeDesc node_description(const char *name, ReaperUiNodeKind kind) {
    ReaperUiNodeDesc node;
    memset(&node, 0, sizeof node);
    node.name = name;
    node.kind = kind;
    node.layout = REAPER_UI_LAYOUT_ABSOLUTE;
    node.role = REAPER_UI_ROLE_GENERIC;
    node.style.opacity = 1.0;
    node.style.font_size = 16.0;
    node.style.font_weight = 400u;
    node.visible = 1;
    node.enabled = 1;
    return node;
}

static int probe_begin(void *context, double width, double height) {
    RenderProbe *probe = (RenderProbe *)context;
    assert(width == 320.0);
    assert(height == 180.0);
    ++probe->begins;
    return 0;
}

static int probe_draw(void *context, const ReaperUiRenderCommandV2 *command) {
    RenderProbe *probe = (RenderProbe *)context;
    assert(command != NULL);
    assert(command->struct_size == sizeof *command);
    assert(command->abi_version == REAPER_UI_COMPOSITOR_ABI_V2);
    assert(command->reserved == 0u);
    assert(command->node != NULL);
    assert(command->paint != NULL);
    assert(reaper_ui_paint_v2_validate(command->paint) == REAPER_UI_OK);
    ++probe->draws;
    probe->last_node_id = command->node->id;
    probe->last_opacity = command->effective_opacity;
    probe->last_transform_x = command->world_transform[4];
    if (command->has_clip) {
        probe->last_clip_x = command->clip_bounds.x;
        probe->last_clip_y = command->clip_bounds.y;
    }
    if (command->paint->fill_kind == REAPER_UI_FILL_LINEAR_GRADIENT) ++probe->gradient_nodes;
    if (command->paint->primitive_override == REAPER_UI_PRIMITIVE_PATH) ++probe->path_nodes;
    if (command->has_clip) ++probe->clipped_nodes;
    return probe->fail_draw ? 1 : 0;
}

static int probe_end(void *context) {
    RenderProbe *probe = (RenderProbe *)context;
    ++probe->ends;
    return 0;
}

static ReaperUiRendererV2 make_renderer(RenderProbe *probe) {
    ReaperUiRendererV2 renderer;
    memset(&renderer, 0, sizeof renderer);
    renderer.struct_size = (uint32_t)sizeof renderer;
    renderer.abi_version = REAPER_UI_COMPOSITOR_ABI_V2;
    renderer.context = probe;
    renderer.begin = probe_begin;
    renderer.draw_node = probe_draw;
    renderer.end = probe_end;
    return renderer;
}

static ReaperUiPaintV2 make_linear_paint(void) {
    ReaperUiPaintV2 paint;
    reaper_ui_paint_v2_init(&paint);
    paint.fill_kind = REAPER_UI_FILL_LINEAR_GRADIENT;
    paint.gradient_stop_count = 2u;
    paint.gradient_x1 = 0.0;
    paint.gradient_y1 = 0.0;
    paint.gradient_x2 = 1.0;
    paint.gradient_y2 = 1.0;
    paint.gradient_stops[0].offset = 0.0;
    paint.gradient_stops[0].color = (ReaperUiColor){255u, 230u, 0u, 255u};
    paint.gradient_stops[1].offset = 1.0;
    paint.gradient_stops[1].color = (ReaperUiColor){255u, 255u, 255u, 255u};
    paint.shadow_count = 2u;
    paint.shadows[0].offset_x = 0.0;
    paint.shadows[0].offset_y = 8.0;
    paint.shadows[0].blur = 18.0;
    paint.shadows[0].spread = 2.0;
    paint.shadows[0].color = (ReaperUiColor){0u, 0u, 0u, 96u};
    paint.shadows[1].offset_x = 0.0;
    paint.shadows[1].offset_y = 2.0;
    paint.shadows[1].blur = 4.0;
    paint.shadows[1].spread = -1.0;
    paint.shadows[1].color = (ReaperUiColor){255u, 230u, 0u, 64u};
    paint.corner_radii[0] = 18.0;
    paint.corner_radii[1] = 6.0;
    paint.corner_radii[2] = 18.0;
    paint.corner_radii[3] = 6.0;
    paint.transform_enabled = 1u;
    paint.transform[4] = 4.0;
    paint.transform[5] = 3.0;
    paint.blend_mode = REAPER_UI_BLEND_SCREEN;
    return paint;
}

static void test_advanced_scene_composition_and_svg(void) {
    ReaperUiScene *scene = NULL;
    ReaperUiCompositorV2 *compositor = NULL;
    ReaperUiNodeDesc viewport;
    ReaperUiNodeDesc card;
    ReaperUiNodeDesc title;
    ReaperUiNodeDesc icon;
    ReaperUiPaintV2 card_paint;
    ReaperUiPaintV2 title_paint;
    ReaperUiPaintV2 icon_paint;
    ReaperUiPaintV2 fetched_paint;
    RenderProbe probe = {0};
    ReaperUiRendererV2 renderer = make_renderer(&probe);
    uint32_t viewport_id = 0u;
    uint32_t card_id = 0u;
    uint32_t title_id = 0u;
    uint32_t icon_id = 0u;
    char *svg = (char *)malloc(256u * 1024u);
    size_t svg_bytes = 0u;

    assert(svg != NULL);
    assert(reaper_ui_scene_create(320.0, 180.0, 12u, &scene) == REAPER_UI_OK);

    viewport = node_description("viewport", REAPER_UI_NODE_CONTAINER);
    viewport.width = 320.0;
    viewport.height = 180.0;
    viewport.style.opacity = 0.8;
    assert(reaper_ui_scene_add_node(scene, &viewport, &viewport_id) == REAPER_UI_OK);

    card = node_description("hero-card", REAPER_UI_NODE_ROUNDED_RECT);
    card.parent_id = viewport_id;
    card.x = 20.0;
    card.y = 16.0;
    card.width = 240.0;
    card.height = 128.0;
    card.style.opacity = 0.9;
    card.style.stroke = (ReaperUiColor){255u, 255u, 255u, 48u};
    card.style.stroke_width = 1.0;
    card.style.corner_radius = 16.0;
    assert(reaper_ui_scene_add_node(scene, &card, &card_id) == REAPER_UI_OK);

    title = node_description("hero-title", REAPER_UI_NODE_TEXT);
    title.parent_id = card_id;
    title.x = 14.0;
    title.y = 12.0;
    title.width = 210.0;
    title.height = 32.0;
    title.text = "Reaper <Studio> & renderer";
    title.role = REAPER_UI_ROLE_HEADING;
    title.accessible_name = "Reaper Studio heading";
    title.style.fill = (ReaperUiColor){255u, 255u, 255u, 255u};
    title.style.font_size = 24.0;
    title.style.font_weight = 700u;
    assert(reaper_ui_scene_add_node(scene, &title, &title_id) == REAPER_UI_OK);

    icon = node_description("hero-mark", REAPER_UI_NODE_ELLIPSE);
    icon.parent_id = card_id;
    icon.x = 16.0;
    icon.y = 64.0;
    icon.width = 48.0;
    icon.height = 48.0;
    icon.style.fill = (ReaperUiColor){255u, 230u, 0u, 255u};
    assert(reaper_ui_scene_add_node(scene, &icon, &icon_id) == REAPER_UI_OK);

    assert(reaper_ui_scene_layout(scene, 320.0, 180.0) == REAPER_UI_OK);
    assert(reaper_ui_compositor_v2_create(scene, &compositor) == REAPER_UI_OK);

    reaper_ui_paint_v2_init(&card_paint);
    card_paint.flags = REAPER_UI_PAINT_CLIP_CHILDREN;
    assert(reaper_ui_paint_v2_validate(&card_paint) == REAPER_UI_OK);
    assert(reaper_ui_compositor_v2_set_paint(compositor, viewport_id, &card_paint) == REAPER_UI_OK);

    card_paint = make_linear_paint();
    card_paint.flags = REAPER_UI_PAINT_CLIP_CHILDREN;
    assert(reaper_ui_paint_v2_validate(&card_paint) == REAPER_UI_OK);
    assert(reaper_ui_compositor_v2_set_paint(compositor, card_id, &card_paint) == REAPER_UI_OK);

    reaper_ui_paint_v2_init(&title_paint);
    (void)snprintf(title_paint.font_family, sizeof title_paint.font_family, "%s", "Inter, Segoe UI");
    title_paint.letter_spacing = 0.2;
    title_paint.line_height = 30.0;
    assert(reaper_ui_compositor_v2_set_paint(compositor, title_id, &title_paint) == REAPER_UI_OK);

    reaper_ui_paint_v2_init(&icon_paint);
    icon_paint.primitive_override = REAPER_UI_PRIMITIVE_PATH;
    (void)snprintf(icon_paint.path_data, sizeof icon_paint.path_data,
                   "%s", "M 0 24 C 0 10 10 0 24 0 C 38 0 48 10 48 24 C 48 38 38 48 24 48 Z");
    icon_paint.blend_mode = REAPER_UI_BLEND_OVERLAY;
    assert(reaper_ui_compositor_v2_set_paint(compositor, icon_id, &icon_paint) == REAPER_UI_OK);

    assert(reaper_ui_compositor_v2_get_paint(compositor, card_id, &fetched_paint) == REAPER_UI_OK);
    assert(fetched_paint.fill_kind == REAPER_UI_FILL_LINEAR_GRADIENT);
    assert(fetched_paint.shadow_count == 2u);

    assert(reaper_ui_compositor_v2_render(compositor, &renderer) == REAPER_UI_OK);
    assert(probe.begins == 1u && probe.ends == 1u);
    assert(probe.draws == 3u);
    assert(probe.gradient_nodes == 1u);
    assert(probe.path_nodes == 1u);
    assert(probe.clipped_nodes >= 2u);
    assert(probe.last_node_id == icon_id);
    assert(fabs(probe.last_opacity - 0.72) < 0.0001);
    assert(fabs(probe.last_transform_x - 4.0) < 0.0001);
    assert(fabs(probe.last_clip_x - 24.0) < 0.0001);
    assert(fabs(probe.last_clip_y - 19.0) < 0.0001);

    assert(reaper_ui_compositor_v2_render_svg(compositor, svg, 256u * 1024u, &svg_bytes) == REAPER_UI_OK);
    assert(svg_bytes > 0u);
    assert(strstr(svg, "<linearGradient") != NULL);
    assert(strstr(svg, "<feGaussianBlur") != NULL);
    assert(strstr(svg, "<feMorphology") != NULL);
    assert(strstr(svg, "in2=\"ui-shadow-spread-1\"") != NULL);
    assert(strstr(svg, "<clipPath") != NULL);
    assert(strstr(svg, "clip-path=\"url(#ui-clip-") != NULL);
    assert(strstr(svg, "matrix(") != NULL);
    assert(strstr(svg, "mix-blend-mode:screen") != NULL);
    assert(strstr(svg, "mix-blend-mode:overlay") != NULL);
    assert(strstr(svg, "<path d=\"M 0 24 C") != NULL);
    assert(strstr(svg, "Inter, Segoe UI") != NULL);
    assert(strstr(svg, "line-height:30.000px") != NULL);
    assert(strstr(svg, "Reaper &lt;Studio&gt; &amp; renderer") != NULL);

    free(svg);
    reaper_ui_compositor_v2_destroy(compositor);
    reaper_ui_scene_destroy(scene);
}

static void test_paint_validation_fails_closed(void) {
    ReaperUiPaintV2 paint;
    reaper_ui_paint_v2_init(&paint);
    assert(reaper_ui_paint_v2_validate(&paint) == REAPER_UI_OK);

    paint.fill_kind = REAPER_UI_FILL_LINEAR_GRADIENT;
    paint.gradient_stop_count = 2u;
    paint.gradient_stops[0].offset = 0.0;
    paint.gradient_stops[1].offset = 0.9;
    assert(reaper_ui_paint_v2_validate(&paint) == REAPER_UI_INVALID_ARGUMENT);

    reaper_ui_paint_v2_init(&paint);
    paint.primitive_override = REAPER_UI_PRIMITIVE_PATH;
    (void)snprintf(paint.path_data, sizeof paint.path_data, "%s", "M 0 0\" onload=alert(1)");
    assert(reaper_ui_paint_v2_validate(&paint) == REAPER_UI_INVALID_ARGUMENT);

    reaper_ui_paint_v2_init(&paint);
    (void)snprintf(paint.font_family, sizeof paint.font_family, "%s", "Inter; fill:red");
    assert(reaper_ui_paint_v2_validate(&paint) == REAPER_UI_INVALID_ARGUMENT);

    reaper_ui_paint_v2_init(&paint);
    paint.transform_enabled = 1u;
    paint.transform[0] = 0.0;
    paint.transform[1] = 0.0;
    paint.transform[2] = 0.0;
    paint.transform[3] = 0.0;
    assert(reaper_ui_paint_v2_validate(&paint) == REAPER_UI_INVALID_ARGUMENT);

    reaper_ui_paint_v2_init(&paint);
    paint.flags = 0x80000000u;
    assert(reaper_ui_paint_v2_validate(&paint) == REAPER_UI_INVALID_ARGUMENT);
}

static void test_renderer_failure_still_closes_frame(void) {
    ReaperUiScene *scene = NULL;
    ReaperUiCompositorV2 *compositor = NULL;
    ReaperUiNodeDesc shape;
    uint32_t shape_id = 0u;
    RenderProbe probe = {0};
    ReaperUiRendererV2 renderer = make_renderer(&probe);

    assert(reaper_ui_scene_create(320.0, 180.0, 4u, &scene) == REAPER_UI_OK);
    shape = node_description("visible-shape", REAPER_UI_NODE_RECT);
    shape.width = 80.0;
    shape.height = 48.0;
    shape.style.fill = (ReaperUiColor){20u, 30u, 40u, 255u};
    assert(reaper_ui_scene_add_node(scene, &shape, &shape_id) == REAPER_UI_OK);
    assert(reaper_ui_scene_layout(scene, 320.0, 180.0) == REAPER_UI_OK);
    assert(reaper_ui_compositor_v2_create(scene, &compositor) == REAPER_UI_OK);

    probe.fail_draw = 1;
    assert(reaper_ui_compositor_v2_render(compositor, &renderer) == REAPER_UI_RENDERER_ERROR);
    assert(probe.begins == 1u && probe.ends == 1u && probe.draws == 1u);

    reaper_ui_compositor_v2_destroy(compositor);
    reaper_ui_scene_destroy(scene);
}

int main(void) {
    test_advanced_scene_composition_and_svg();
    test_paint_validation_fails_closed();
    test_renderer_failure_still_closes_frame();
    puts("Reaper UI compositor v2 tests passed.");
    return 0;
}
