#include "reaper/ui_runtime.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    size_t begins;
    size_t ends;
    size_t rects;
    size_t ellipses;
    size_t lines;
    size_t texts;
    size_t images;
} RenderCounts;

static int test_begin(void *context, double width, double height) {
    RenderCounts *counts = (RenderCounts *)context;
    assert(width == 320.0 && height == 180.0);
    ++counts->begins;
    return 0;
}

static int test_rect(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style) {
    RenderCounts *counts = (RenderCounts *)context;
    assert(bounds->width >= 0.0 && bounds->height >= 0.0);
    (void)style;
    ++counts->rects;
    return 0;
}

static int test_ellipse(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style) {
    RenderCounts *counts = (RenderCounts *)context;
    assert(bounds->width > 0.0 && bounds->height > 0.0);
    (void)style;
    ++counts->ellipses;
    return 0;
}

static int test_line(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style) {
    RenderCounts *counts = (RenderCounts *)context;
    (void)bounds;
    (void)style;
    ++counts->lines;
    return 0;
}

static int test_text(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style,
                     const char *text) {
    RenderCounts *counts = (RenderCounts *)context;
    assert(bounds->height > 0.0);
    assert(text != NULL);
    (void)style;
    ++counts->texts;
    return 0;
}

static int test_image(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style,
                      const char *asset_key) {
    RenderCounts *counts = (RenderCounts *)context;
    assert(bounds->width > 0.0 && bounds->height > 0.0);
    assert(strcmp(asset_key, "assets/mark.svg") == 0);
    (void)style;
    ++counts->images;
    return 0;
}

static int test_end(void *context) {
    RenderCounts *counts = (RenderCounts *)context;
    ++counts->ends;
    return 0;
}

static int test_begin_any(void *context, double width, double height) {
    RenderCounts *counts = (RenderCounts *)context;
    assert(width > 0.0 && height > 0.0);
    ++counts->begins;
    return 0;
}

static int test_text_failure(void *context, const ReaperUiRect *bounds,
                             const ReaperUiStyle *style, const char *text) {
    (void)context;
    (void)bounds;
    (void)style;
    (void)text;
    return 1;
}

static ReaperUiNodeDesc node_description(const char *name, ReaperUiNodeKind kind,
                                          ReaperUiLayout layout) {
    ReaperUiNodeDesc node;
    memset(&node, 0, sizeof node);
    node.name = name;
    node.kind = kind;
    node.layout = layout;
    node.role = REAPER_UI_ROLE_GENERIC;
    node.style.opacity = 1.0;
    node.style.font_size = 16.0;
    node.style.font_weight = 400u;
    node.visible = 1;
    node.enabled = 1;
    return node;
}

static void test_scene_layout_render_and_interaction(void) {
    ReaperUiScene *scene = NULL;
    uint32_t body_id = 0u;
    uint32_t heading_id = 0u;
    uint32_t row_id = 0u;
    uint32_t button_id = 0u;
    uint32_t link_id = 0u;
    uint32_t image_id = 0u;
    uint32_t hit_id = 999u;
    uint32_t focus_id = 0u;
    ReaperUiNodeDesc body;
    ReaperUiNodeDesc heading;
    ReaperUiNodeDesc row;
    ReaperUiNodeDesc button;
    ReaperUiNodeDesc button_label;
    ReaperUiNodeDesc link;
    ReaperUiNodeDesc image;
    ReaperUiNodeInfo info;
    ReaperUiTheme theme;
    RenderCounts counts = {0};
    ReaperUiRenderer renderer;
    size_t svg_bytes = 0u;
    char *svg = (char *)malloc(32768u);
    assert(svg != NULL);

    assert(reaper_ui_scene_create(320.0, 180.0, 32u, &scene) == REAPER_UI_OK);
    assert(reaper_ui_scene_root_id(scene) == 1u);
    assert(reaper_ui_scene_node_count(scene) == 1u);

    body = node_description("workspace", REAPER_UI_NODE_CONTAINER, REAPER_UI_LAYOUT_COLUMN);
    body.width = 320.0;
    body.height = 180.0;
    body.padding = 12.0;
    body.gap = 8.0;
    body.style.fill = (ReaperUiColor){20u, 20u, 20u, 255u};
    assert(reaper_ui_scene_add_node(scene, &body, &body_id) == REAPER_UI_OK);

    heading = node_description("heading", REAPER_UI_NODE_TEXT, REAPER_UI_LAYOUT_ABSOLUTE);
    heading.parent_id = body_id;
    heading.width = 296.0;
    heading.height = 24.0;
    heading.text = "Reaper <UI> & renderer";
    heading.role = REAPER_UI_ROLE_HEADING;
    heading.accessible_name = "Reaper UI renderer";
    heading.style.fill = (ReaperUiColor){255u, 255u, 255u, 255u};
    heading.style.font_size = 18.0;
    heading.style.font_weight = 700u;
    assert(reaper_ui_scene_add_node(scene, &heading, &heading_id) == REAPER_UI_OK);

    row = node_description("actions", REAPER_UI_NODE_CONTAINER, REAPER_UI_LAYOUT_ROW);
    row.parent_id = body_id;
    row.width = 296.0;
    row.height = 48.0;
    row.gap = 10.0;
    assert(reaper_ui_scene_add_node(scene, &row, &row_id) == REAPER_UI_OK);

    button = node_description("build-button", REAPER_UI_NODE_ROUNDED_RECT, REAPER_UI_LAYOUT_ABSOLUTE);
    button.parent_id = row_id;
    button.width = 112.0;
    button.height = 40.0;
    button.role = REAPER_UI_ROLE_BUTTON;
    button.accessible_name = "Build project";
    button.focusable = 1;
    button.interactive = 1;
    button.style.fill = (ReaperUiColor){255u, 230u, 0u, 255u};
    button.style.corner_radius = 8.0;
    assert(reaper_ui_scene_add_node(scene, &button, &button_id) == REAPER_UI_OK);

    button_label = node_description("build-label", REAPER_UI_NODE_TEXT, REAPER_UI_LAYOUT_ABSOLUTE);
    button_label.parent_id = button_id;
    button_label.x = 10.0;
    button_label.y = 7.0;
    button_label.width = 92.0;
    button_label.height = 24.0;
    button_label.text = "Build";
    button_label.style.fill = (ReaperUiColor){10u, 10u, 10u, 255u};
    button_label.style.text_align = REAPER_UI_ALIGN_CENTER;
    assert(reaper_ui_scene_add_node(scene, &button_label, NULL) == REAPER_UI_INVALID_ARGUMENT);
    {
        uint32_t label_id = 0u;
        assert(reaper_ui_scene_add_node(scene, &button_label, &label_id) == REAPER_UI_OK);
        assert(label_id != 0u);
    }

    link = node_description("docs-link", REAPER_UI_NODE_TEXT, REAPER_UI_LAYOUT_ABSOLUTE);
    link.parent_id = row_id;
    link.width = 120.0;
    link.height = 28.0;
    link.text = "Documentation";
    link.role = REAPER_UI_ROLE_LINK;
    link.accessible_name = "Open documentation";
    link.focusable = 1;
    link.interactive = 1;
    link.style.fill = (ReaperUiColor){255u, 255u, 255u, 255u};
    assert(reaper_ui_scene_add_node(scene, &link, &link_id) == REAPER_UI_OK);

    image = node_description("brand-mark", REAPER_UI_NODE_IMAGE, REAPER_UI_LAYOUT_ABSOLUTE);
    image.parent_id = body_id;
    image.x = 0.0;
    image.y = 100.0;
    image.width = 32.0;
    image.height = 32.0;
    image.asset_key = "assets/mark.svg";
    image.role = REAPER_UI_ROLE_IMAGE;
    image.accessible_name = "Reaper mark";
    assert(reaper_ui_scene_add_node(scene, &image, &image_id) == REAPER_UI_OK);
    assert(image_id != 0u);

    assert(reaper_ui_scene_layout(scene, 320.0, 180.0) == REAPER_UI_OK);
    assert(reaper_ui_scene_get_node(scene, body_id, &info) == REAPER_UI_OK);
    assert(info.bounds.width == 320.0 && info.bounds.height == 180.0);
    assert(reaper_ui_scene_get_node(scene, row_id, &info) == REAPER_UI_OK);
    assert(info.bounds.x == 12.0);
    assert(reaper_ui_scene_get_node(scene, button_id, &info) == REAPER_UI_OK);
    assert(info.bounds.x == 12.0);
    assert(info.bounds.width == 112.0);

    assert(reaper_ui_scene_validate_accessibility(scene) == REAPER_UI_OK);
    assert(reaper_ui_scene_accessibility_count(scene) >= 4u);
    assert(reaper_ui_scene_hit_test(scene, 30.0, 70.0, &hit_id) == REAPER_UI_OK);
    assert(hit_id == button_id);
    assert(reaper_ui_scene_hit_test(scene, 300.0, 170.0, &hit_id) == REAPER_UI_OK);
    assert(hit_id == 0u);
    assert(reaper_ui_scene_focus_next(scene, 0u, 0, &focus_id) == REAPER_UI_OK);
    assert(focus_id == button_id);
    assert(reaper_ui_scene_focus_next(scene, button_id, 0, &focus_id) == REAPER_UI_OK);
    assert(focus_id == link_id);
    assert(reaper_ui_scene_focus_next(scene, link_id, 0, &focus_id) == REAPER_UI_OK);
    assert(focus_id == button_id);
    assert(reaper_ui_scene_focus_next(scene, 0u, 1, &focus_id) == REAPER_UI_OK);
    assert(focus_id == link_id);

    assert(reaper_ui_scene_set_enabled(scene, button_id, 0) == REAPER_UI_OK);
    assert(reaper_ui_scene_hit_test(scene, 30.0, 70.0, &hit_id) == REAPER_UI_OK);
    assert(hit_id == 0u);
    assert(reaper_ui_scene_set_enabled(scene, button_id, 1) == REAPER_UI_OK);
    assert(reaper_ui_scene_set_visible(scene, body_id, 0) == REAPER_UI_OK);
    assert(reaper_ui_scene_hit_test(scene, 30.0, 70.0, &hit_id) == REAPER_UI_OK);
    assert(hit_id == 0u);
    assert(reaper_ui_scene_set_visible(scene, body_id, 1) == REAPER_UI_OK);

    assert(reaper_ui_scene_set_text(scene, heading_id, "Reaper & native UI") == REAPER_UI_OK);
    assert(reaper_ui_scene_render_svg(scene, svg, 32768u, &svg_bytes) == REAPER_UI_OK);
    assert(svg_bytes > 0u);
    assert(strstr(svg, "<svg") != NULL);
    assert(strstr(svg, "Reaper &amp; native UI") != NULL);
    assert(strstr(svg, "assets/mark.svg") != NULL);
    assert(strstr(svg, "Build") != NULL);

    memset(&renderer, 0, sizeof renderer);
    renderer.abi_version = REAPER_UI_RUNTIME_ABI_V1;
    renderer.context = &counts;
    renderer.begin = test_begin;
    renderer.draw_rect = test_rect;
    renderer.draw_ellipse = test_ellipse;
    renderer.draw_line = test_line;
    renderer.draw_text = test_text;
    renderer.draw_image = test_image;
    renderer.end = test_end;
    assert(reaper_ui_scene_render(scene, &renderer) == REAPER_UI_OK);
    assert(counts.begins == 1u && counts.ends == 1u);
    assert(counts.rects >= 1u && counts.texts == 3u && counts.images == 1u);

    assert(reaper_ui_theme_get(REAPER_UI_THEME_DARK, &theme) == REAPER_UI_OK);
    assert(theme.accent.r == 255u && theme.accent.g == 230u && theme.page.r == 5u);
    assert(theme.muted_text.r == 163u);
    assert(reaper_ui_theme_get(REAPER_UI_THEME_LIGHT, &theme) == REAPER_UI_OK);
    assert(theme.page.r == 252u && theme.text.r == 5u);
    assert(reaper_ui_theme_get((ReaperUiThemeMode)99, &theme) == REAPER_UI_INVALID_ARGUMENT);

    assert(reaper_ui_scene_render_svg(scene, svg, 12u, &svg_bytes) == REAPER_UI_BUFFER_TOO_SMALL);
    assert(reaper_ui_scene_set_text(scene, heading_id, "") == REAPER_UI_OK);
    assert(reaper_ui_scene_set_text(scene, heading_id, NULL) == REAPER_UI_INVALID_ARGUMENT);

    free(svg);
    reaper_ui_scene_destroy(scene);
}

static void test_validation_and_accessibility_fail_closed(void) {
    ReaperUiScene *scene = NULL;
    ReaperUiNodeDesc control;
    uint32_t node_id = 0u;
    assert(reaper_ui_scene_create(640.0, 480.0, 2u, &scene) == REAPER_UI_OK);
    control = node_description("unnamed-control", REAPER_UI_NODE_RECT, REAPER_UI_LAYOUT_ABSOLUTE);
    control.width = 100.0;
    control.height = 40.0;
    control.interactive = 1;
    control.focusable = 1;
    control.role = REAPER_UI_ROLE_BUTTON;
    assert(reaper_ui_scene_add_node(scene, &control, &node_id) == REAPER_UI_OK);
    assert(reaper_ui_scene_validate_accessibility(scene) == REAPER_UI_ACCESSIBILITY_ERROR);
    assert(reaper_ui_scene_add_node(scene, &control, &node_id) == REAPER_UI_CAPACITY_EXCEEDED);
    control.asset_key = "https://example.invalid/image.svg";
    control.kind = REAPER_UI_NODE_IMAGE;
    control.interactive = 0;
    control.role = REAPER_UI_ROLE_IMAGE;
    assert(reaper_ui_scene_add_node(scene, &control, &node_id) == REAPER_UI_INVALID_ARGUMENT);
    reaper_ui_scene_destroy(scene);

    assert(reaper_ui_scene_create(0.0, 480.0, 2u, &scene) == REAPER_UI_INVALID_ARGUMENT);
    assert(scene == NULL);
    assert(strcmp(reaper_ui_result_name(REAPER_UI_OK), "ok") == 0);
}

static void test_grid_layout(void) {
    ReaperUiScene *scene = NULL;
    ReaperUiNodeDesc grid;
    ReaperUiNodeDesc tile;
    ReaperUiNodeInfo info;
    uint32_t grid_id = 0u;
    uint32_t tile_ids[4] = {0u, 0u, 0u, 0u};
    size_t index;

    assert(reaper_ui_scene_create(300.0, 240.0, 8u, &scene) == REAPER_UI_OK);
    grid = node_description("tile-grid", REAPER_UI_NODE_CONTAINER, REAPER_UI_LAYOUT_GRID);
    grid.width = 300.0;
    grid.height = 240.0;
    grid.padding = 12.0;
    grid.gap = 6.0;
    grid.grid_columns = 3u;
    assert(reaper_ui_scene_add_node(scene, &grid, &grid_id) == REAPER_UI_OK);

    tile = node_description("tile", REAPER_UI_NODE_ROUNDED_RECT, REAPER_UI_LAYOUT_ABSOLUTE);
    tile.parent_id = grid_id;
    tile.width = 80.0;
    tile.height = 40.0;
    tile.style.corner_radius = 6.0;
    for (index = 0u; index < 4u; ++index)
        assert(reaper_ui_scene_add_node(scene, &tile, &tile_ids[index]) == REAPER_UI_OK);

    assert(reaper_ui_scene_layout(scene, 300.0, 240.0) == REAPER_UI_OK);
    assert(reaper_ui_scene_get_node(scene, tile_ids[0], &info) == REAPER_UI_OK);
    assert(info.bounds.x == 12.0 && info.bounds.y == 12.0);
    assert(reaper_ui_scene_get_node(scene, tile_ids[1], &info) == REAPER_UI_OK);
    assert(info.bounds.x == 106.0 && info.bounds.y == 12.0);
    assert(reaper_ui_scene_get_node(scene, tile_ids[2], &info) == REAPER_UI_OK);
    assert(info.bounds.x == 200.0 && info.bounds.y == 12.0);
    assert(reaper_ui_scene_get_node(scene, tile_ids[3], &info) == REAPER_UI_OK);
    assert(info.bounds.x == 12.0 && info.bounds.y == 58.0);
    reaper_ui_scene_destroy(scene);
}

static void test_renderer_cleanup_after_failure(void) {
    ReaperUiScene *scene = NULL;
    ReaperUiNodeDesc text_node;
    uint32_t node_id = 0u;
    RenderCounts counts = {0};
    ReaperUiRenderer renderer;

    assert(reaper_ui_scene_create(160.0, 80.0, 4u, &scene) == REAPER_UI_OK);
    text_node = node_description("text", REAPER_UI_NODE_TEXT, REAPER_UI_LAYOUT_ABSOLUTE);
    text_node.width = 120.0;
    text_node.height = 24.0;
    text_node.text = "Failure path";
    text_node.style.fill = (ReaperUiColor){255u, 255u, 255u, 255u};
    assert(reaper_ui_scene_add_node(scene, &text_node, &node_id) == REAPER_UI_OK);

    memset(&renderer, 0, sizeof renderer);
    renderer.abi_version = REAPER_UI_RUNTIME_ABI_V1;
    renderer.context = &counts;
    renderer.begin = test_begin_any;
    renderer.draw_text = test_text_failure;
    renderer.end = test_end;
    assert(reaper_ui_scene_render(scene, &renderer) == REAPER_UI_RENDERER_ERROR);
    assert(counts.begins == 1u && counts.ends == 1u);
    reaper_ui_scene_destroy(scene);
}

static void test_hit_test_matches_paint_order(void) {
    ReaperUiScene *scene = NULL;
    ReaperUiNodeDesc first_group;
    ReaperUiNodeDesc later_sibling;
    ReaperUiNodeDesc late_child;
    uint32_t first_group_id = 0u;
    uint32_t later_sibling_id = 0u;
    uint32_t late_child_id = 0u;
    uint32_t hit_id = 0u;

    assert(reaper_ui_scene_create(200.0, 120.0, 8u, &scene) == REAPER_UI_OK);
    first_group = node_description("first-group", REAPER_UI_NODE_CONTAINER, REAPER_UI_LAYOUT_ABSOLUTE);
    first_group.width = 100.0;
    first_group.height = 100.0;
    assert(reaper_ui_scene_add_node(scene, &first_group, &first_group_id) == REAPER_UI_OK);

    later_sibling = node_description("later-sibling", REAPER_UI_NODE_RECT, REAPER_UI_LAYOUT_ABSOLUTE);
    later_sibling.width = 100.0;
    later_sibling.height = 100.0;
    later_sibling.interactive = 1;
    later_sibling.focusable = 1;
    later_sibling.role = REAPER_UI_ROLE_BUTTON;
    later_sibling.accessible_name = "Later sibling";
    assert(reaper_ui_scene_add_node(scene, &later_sibling, &later_sibling_id) == REAPER_UI_OK);

    /* This child receives a larger ID but is painted before the later sibling. */
    late_child = node_description("late-child", REAPER_UI_NODE_RECT, REAPER_UI_LAYOUT_ABSOLUTE);
    late_child.parent_id = first_group_id;
    late_child.width = 100.0;
    late_child.height = 100.0;
    late_child.interactive = 1;
    late_child.focusable = 1;
    late_child.role = REAPER_UI_ROLE_BUTTON;
    late_child.accessible_name = "Late child";
    assert(reaper_ui_scene_add_node(scene, &late_child, &late_child_id) == REAPER_UI_OK);
    assert(late_child_id > later_sibling_id);

    assert(reaper_ui_scene_layout(scene, 200.0, 120.0) == REAPER_UI_OK);
    assert(reaper_ui_scene_hit_test(scene, 50.0, 50.0, &hit_id) == REAPER_UI_OK);
    assert(hit_id == later_sibling_id);
    assert(reaper_ui_scene_validate_accessibility(scene) == REAPER_UI_OK);
    reaper_ui_scene_destroy(scene);
}


static void test_fractional_scale_and_damage_tracking(void) {
    ReaperUiScene *scene = NULL;
    ReaperUiNodeDesc first;
    ReaperUiNodeDesc second;
    ReaperUiNodeDesc overlap;
    ReaperUiDeviceRect physical;
    ReaperUiRect logical = {-0.2, 1.1, 2.1, 1.1};
    ReaperUiRect damaged;
    uint32_t first_id = 0u;
    uint32_t second_id = 0u;
    uint32_t overlap_id = 0u;
    double scale_x = 0.0;
    double scale_y = 0.0;
    int full = 0;

    assert(reaper_ui_scene_create(200.0, 100.0, 8u, &scene) == REAPER_UI_OK);
    assert(reaper_ui_scene_get_device_scale(scene, &scale_x, &scale_y) == REAPER_UI_OK);
    assert(scale_x == 1.0 && scale_y == 1.0);
    assert(reaper_ui_scene_damage_is_full(scene, &full) == REAPER_UI_OK && full == 1);
    assert(reaper_ui_scene_damage_count(scene) == 1u);
    assert(reaper_ui_scene_damage_clear(scene) == REAPER_UI_OK);

    assert(reaper_ui_scene_set_device_scale(scene, 1.25, 1.5) == REAPER_UI_OK);
    assert(reaper_ui_scene_get_device_scale(scene, &scale_x, &scale_y) == REAPER_UI_OK);
    assert(scale_x == 1.25 && scale_y == 1.5);
    assert(reaper_ui_scene_damage_is_full(scene, &full) == REAPER_UI_OK && full == 1);
    assert(reaper_ui_scene_damage_clear(scene) == REAPER_UI_OK);
    assert(reaper_ui_scene_logical_to_device(scene, &logical, &physical) == REAPER_UI_OK);
    assert(physical.x == -1 && physical.y == 1);
    assert(physical.width == 4 && physical.height == 3);
    assert(reaper_ui_scene_set_device_scale(scene, 0.49, 1.0) == REAPER_UI_INVALID_ARGUMENT);
    assert(reaper_ui_scene_set_device_scale(scene, 1.0, 4.01) == REAPER_UI_INVALID_ARGUMENT);
    assert(reaper_ui_scene_set_device_scale(scene, 0.5, 4.0) == REAPER_UI_OK);

    first = node_description("first-label", REAPER_UI_NODE_TEXT, REAPER_UI_LAYOUT_ABSOLUTE);
    first.x = 10.0; first.y = 10.0; first.width = 10.0; first.height = 10.0; first.text = "before";
    assert(reaper_ui_scene_add_node(scene, &first, &first_id) == REAPER_UI_OK);
    second = node_description("second-label", REAPER_UI_NODE_TEXT, REAPER_UI_LAYOUT_ABSOLUTE);
    second.x = 25.0; second.y = 10.0; second.width = 10.0; second.height = 10.0; second.text = "before";
    assert(reaper_ui_scene_add_node(scene, &second, &second_id) == REAPER_UI_OK);
    overlap = node_description("overlap-label", REAPER_UI_NODE_TEXT, REAPER_UI_LAYOUT_ABSOLUTE);
    overlap.x = 18.0; overlap.y = 12.0; overlap.width = 10.0; overlap.height = 10.0; overlap.text = "before";
    assert(reaper_ui_scene_add_node(scene, &overlap, &overlap_id) == REAPER_UI_OK);
    assert(reaper_ui_scene_layout(scene, 200.0, 100.0) == REAPER_UI_OK);
    assert(reaper_ui_scene_damage_clear(scene) == REAPER_UI_OK);

    assert(reaper_ui_scene_set_text(scene, first_id, "changed") == REAPER_UI_OK);
    assert(reaper_ui_scene_set_text(scene, second_id, "changed") == REAPER_UI_OK);
    assert(reaper_ui_scene_damage_count(scene) == 2u);
    assert(reaper_ui_scene_set_text(scene, overlap_id, "changed") == REAPER_UI_OK);
    /* The overlapping third region bridges the two earlier regions. */
    assert(reaper_ui_scene_damage_count(scene) == 1u);
    assert(reaper_ui_scene_damage_at(scene, 0u, &damaged) == REAPER_UI_OK);
    assert(damaged.x == 10.0 && damaged.y == 10.0);
    assert(damaged.width == 25.0 && damaged.height == 12.0);
    assert(reaper_ui_scene_damage_at(scene, 1u, &damaged) == REAPER_UI_INVALID_ARGUMENT);

    assert(reaper_ui_scene_set_enabled(scene, second_id, 0) == REAPER_UI_OK);
    assert(reaper_ui_scene_set_visible(scene, first_id, 0) == REAPER_UI_OK);
    assert(reaper_ui_scene_damage_is_full(scene, &full) == REAPER_UI_OK && full == 0);
    assert(reaper_ui_scene_layout(scene, 180.0, 90.0) == REAPER_UI_OK);
    assert(reaper_ui_scene_damage_is_full(scene, &full) == REAPER_UI_OK && full == 1);
    assert(reaper_ui_scene_damage_count(scene) == 1u);
    assert(reaper_ui_scene_damage_at(scene, 0u, &damaged) == REAPER_UI_OK);
    assert(damaged.width == 180.0 && damaged.height == 90.0);
    reaper_ui_scene_destroy(scene);
}

static void test_damage_queue_overflow_falls_back_to_full(void) {
    ReaperUiScene *scene = NULL;
    uint32_t node_ids[65];
    size_t index;
    int full = 0;
    ReaperUiRect damaged;

    assert(reaper_ui_scene_create(1400.0, 40.0, 80u, &scene) == REAPER_UI_OK);
    for (index = 0u; index < 65u; ++index) {
        ReaperUiNodeDesc item = node_description("damage-cell", REAPER_UI_NODE_TEXT, REAPER_UI_LAYOUT_ABSOLUTE);
        item.x = (double)index * 20.0;
        item.y = 5.0;
        item.width = 8.0;
        item.height = 8.0;
        item.text = "initial";
        assert(reaper_ui_scene_add_node(scene, &item, &node_ids[index]) == REAPER_UI_OK);
    }
    assert(reaper_ui_scene_layout(scene, 1400.0, 40.0) == REAPER_UI_OK);
    assert(reaper_ui_scene_damage_clear(scene) == REAPER_UI_OK);
    for (index = 0u; index < 65u; ++index)
        assert(reaper_ui_scene_set_text(scene, node_ids[index], "updated") == REAPER_UI_OK);
    assert(reaper_ui_scene_damage_is_full(scene, &full) == REAPER_UI_OK && full == 1);
    assert(reaper_ui_scene_damage_count(scene) == 1u);
    assert(reaper_ui_scene_damage_at(scene, 0u, &damaged) == REAPER_UI_OK);
    assert(damaged.x == 0.0 && damaged.y == 0.0);
    assert(damaged.width == 1400.0 && damaged.height == 40.0);
    reaper_ui_scene_destroy(scene);
}


typedef struct {
    RenderCounts counts;
    size_t clears;
    size_t clips;
    size_t pops;
    size_t draw_calls;
    ReaperUiRect cleared[4];
} PartialCounts;

static int partial_clear(void *context, const ReaperUiRect *region) {
    PartialCounts *counts = (PartialCounts *)context;
    assert(region->width > 0.0 && region->height > 0.0);
    assert(counts->clears < 4u);
    counts->cleared[counts->clears++] = *region;
    return 0;
}

static int partial_push_clip(void *context, const ReaperUiRect *region) {
    PartialCounts *counts = (PartialCounts *)context;
    assert(region->width > 0.0 && region->height > 0.0);
    ++counts->clips;
    return 0;
}

static int partial_pop_clip(void *context) {
    PartialCounts *counts = (PartialCounts *)context;
    ++counts->pops;
    return 0;
}

static int partial_draw_rect(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style) {
    PartialCounts *counts = (PartialCounts *)context;
    assert(bounds->width > 0.0 && bounds->height > 0.0);
    (void)style;
    ++counts->draw_calls;
    return 0;
}

static int partial_begin(void *context, double width, double height) {
    PartialCounts *counts = (PartialCounts *)context;
    assert(width == 200.0 && height == 100.0);
    ++counts->counts.begins;
    return 0;
}

static int partial_end(void *context) {
    PartialCounts *counts = (PartialCounts *)context;
    ++counts->counts.ends;
    return 0;
}

static void test_partial_renderer_consumes_only_dirty_regions(void) {
    ReaperUiScene *scene = NULL;
    ReaperUiNodeDesc first;
    ReaperUiNodeDesc second;
    uint32_t first_id = 0u;
    uint32_t second_id = 0u;
    ReaperUiPartialRenderer partial;
    PartialCounts counts;
    int full = 1;

    memset(&counts, 0, sizeof counts);
    memset(&partial, 0, sizeof partial);
    assert(reaper_ui_scene_create(200.0, 100.0, 8u, &scene) == REAPER_UI_OK);
    first = node_description("first", REAPER_UI_NODE_RECT, REAPER_UI_LAYOUT_ABSOLUTE);
    first.x = 10.0; first.y = 10.0; first.width = 20.0; first.height = 20.0;
    first.style.fill = (ReaperUiColor){255u, 0u, 0u, 255u};
    assert(reaper_ui_scene_add_node(scene, &first, &first_id) == REAPER_UI_OK);
    second = node_description("second", REAPER_UI_NODE_RECT, REAPER_UI_LAYOUT_ABSOLUTE);
    second.x = 150.0; second.y = 60.0; second.width = 20.0; second.height = 20.0;
    second.style.fill = (ReaperUiColor){0u, 255u, 0u, 255u};
    assert(reaper_ui_scene_add_node(scene, &second, &second_id) == REAPER_UI_OK);
    assert(first_id != second_id);
    assert(reaper_ui_scene_layout(scene, 200.0, 100.0) == REAPER_UI_OK);
    assert(reaper_ui_scene_damage_clear(scene) == REAPER_UI_OK);
    assert(reaper_ui_scene_set_enabled(scene, first_id, 0) == REAPER_UI_OK);
    assert(reaper_ui_scene_damage_count(scene) == 1u);

    partial.abi_version = REAPER_UI_PARTIAL_RENDERER_ABI_V1;
    partial.renderer.abi_version = REAPER_UI_RUNTIME_ABI_V1;
    partial.renderer.context = &counts;
    partial.renderer.begin = partial_begin;
    partial.renderer.draw_rect = partial_draw_rect;
    partial.renderer.end = partial_end;
    partial.clear_region = partial_clear;
    partial.push_clip = partial_push_clip;
    partial.pop_clip = partial_pop_clip;
    assert(reaper_ui_scene_render_partial(scene, &partial) == REAPER_UI_OK);
    assert(counts.clears == 1u && counts.clips == 1u && counts.pops == 1u);
    assert(counts.draw_calls == 1u);
    assert(counts.counts.begins == 1u && counts.counts.ends == 1u);
    assert(counts.cleared[0].x == 10.0 && counts.cleared[0].y == 10.0);
    assert(reaper_ui_scene_damage_count(scene) == 0u);
    assert(reaper_ui_scene_damage_is_full(scene, &full) == REAPER_UI_OK && full == 0);

    assert(reaper_ui_scene_render_partial(scene, &partial) == REAPER_UI_OK);
    assert(counts.counts.begins == 1u && counts.counts.ends == 1u);
    reaper_ui_scene_destroy(scene);
}

static int partial_draw_failure(void *context, const ReaperUiRect *bounds, const ReaperUiStyle *style) {
    (void)context; (void)bounds; (void)style;
    return 1;
}

static void test_partial_renderer_retains_damage_on_failure(void) {
    ReaperUiScene *scene = NULL;
    ReaperUiNodeDesc node;
    uint32_t node_id = 0u;
    ReaperUiPartialRenderer partial;
    PartialCounts counts;
    int full = 0;
    memset(&counts, 0, sizeof counts);
    memset(&partial, 0, sizeof partial);
    assert(reaper_ui_scene_create(200.0, 100.0, 4u, &scene) == REAPER_UI_OK);
    node = node_description("dirty", REAPER_UI_NODE_RECT, REAPER_UI_LAYOUT_ABSOLUTE);
    node.x = 20.0; node.y = 20.0; node.width = 30.0; node.height = 20.0;
    node.style.fill = (ReaperUiColor){20u, 20u, 20u, 255u};
    assert(reaper_ui_scene_add_node(scene, &node, &node_id) == REAPER_UI_OK);
    assert(reaper_ui_scene_layout(scene, 200.0, 100.0) == REAPER_UI_OK);
    assert(reaper_ui_scene_damage_clear(scene) == REAPER_UI_OK);
    assert(reaper_ui_scene_set_enabled(scene, node_id, 0) == REAPER_UI_OK);

    partial.abi_version = REAPER_UI_PARTIAL_RENDERER_ABI_V1;
    partial.renderer.abi_version = REAPER_UI_RUNTIME_ABI_V1;
    partial.renderer.context = &counts;
    partial.renderer.begin = partial_begin;
    partial.renderer.draw_rect = partial_draw_failure;
    partial.renderer.end = partial_end;
    partial.clear_region = partial_clear;
    partial.push_clip = partial_push_clip;
    partial.pop_clip = partial_pop_clip;
    assert(reaper_ui_scene_render_partial(scene, &partial) == REAPER_UI_RENDERER_ERROR);
    assert(reaper_ui_scene_damage_count(scene) == 1u);
    assert(reaper_ui_scene_damage_is_full(scene, &full) == REAPER_UI_OK && full == 0);
    assert(counts.pops == 1u && counts.counts.ends == 1u);
    reaper_ui_scene_destroy(scene);
}

int main(void) {
    test_scene_layout_render_and_interaction();
    test_validation_and_accessibility_fail_closed();
    test_hit_test_matches_paint_order();
    test_grid_layout();
    test_renderer_cleanup_after_failure();
    test_fractional_scale_and_damage_tracking();
    test_damage_queue_overflow_falls_back_to_full();
    test_partial_renderer_consumes_only_dirty_regions();
    test_partial_renderer_retains_damage_on_failure();
    puts("Reaper UI runtime v1 tests passed.");
    return 0;
}
