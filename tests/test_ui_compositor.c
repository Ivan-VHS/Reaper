#include "reaper/ui_compositor.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static ReaperUiPremultipliedPixel *pixel_at(
    ReaperUiSurface *surface, uint32_t x, uint32_t y) {
    return (ReaperUiPremultipliedPixel *)(
        surface->pixels + (size_t)y * surface->stride_bytes + (size_t)x * 4u);
}

static ReaperUiNodeDesc node_description(
    const char *name, ReaperUiNodeKind kind, double x, double y,
    double width, double height) {
    ReaperUiNodeDesc node;
    memset(&node, 0, sizeof node);
    node.name = name;
    node.kind = kind;
    node.layout = REAPER_UI_LAYOUT_ABSOLUTE;
    node.role = REAPER_UI_ROLE_GENERIC;
    node.x = x;
    node.y = y;
    node.width = width;
    node.height = height;
    node.visible = 1;
    node.enabled = 1;
    node.style.opacity = 1.0;
    node.style.font_size = 14.0;
    node.style.font_weight = 400u;
    return node;
}

typedef struct {
    size_t text_calls;
    size_t image_calls;
} HostPaintCounts;

static int host_text(
    void *context, ReaperUiSurface *surface,
    const ReaperUiRect *bounds, const ReaperUiRect *clip,
    const ReaperUiStyle *style, const char *text) {
    HostPaintCounts *counts = (HostPaintCounts *)context;
    assert(surface != NULL);
    assert(bounds->width > 0.0 && clip->width > 0.0);
    assert(style->font_size > 0.0);
    assert(strcmp(text, "DSP") == 0);
    ++counts->text_calls;
    return 0;
}

static int host_image(
    void *context, ReaperUiSurface *surface,
    const ReaperUiRect *bounds, const ReaperUiRect *clip,
    const ReaperUiStyle *style, const char *asset_key) {
    HostPaintCounts *counts = (HostPaintCounts *)context;
    assert(surface != NULL);
    assert(bounds->width > 0.0 && clip->width > 0.0);
    assert(style != NULL);
    assert(strcmp(asset_key, "assets/meter.svg") == 0);
    ++counts->image_calls;
    return 0;
}

static void test_surface_and_shapes(void) {
    uint8_t memory[16u * 16u * 4u];
    ReaperUiSurface surface = {memory, 16u, 16u, 16u * 4u};
    ReaperUiRect rect = {2.0, 2.0, 8.0, 8.0};
    ReaperUiRect clip = {4.0, 4.0, 2.0, 2.0};
    ReaperUiRect rounded = {0.0, 0.0, 12.0, 12.0};
    ReaperUiRect ellipse = {0.0, 0.0, 12.0, 12.0};
    ReaperUiRect line = {1.0, 1.0, 8.0, 0.0};
    size_t required = 0u;

    assert(reaper_ui_surface_validate(&surface, &required) == REAPER_UI_OK);
    assert(required == sizeof memory);
    assert(reaper_ui_surface_clear(&surface, (ReaperUiColor){0u, 0u, 0u, 0u}) == REAPER_UI_OK);
    assert(reaper_ui_surface_fill_rect(
        &surface, &rect, NULL, (ReaperUiColor){255u, 0u, 0u, 255u},
        1.0, REAPER_UI_BLEND_NORMAL) == REAPER_UI_OK);
    assert(pixel_at(&surface, 3u, 3u)->r == 255u);
    assert(pixel_at(&surface, 3u, 3u)->a == 255u);
    assert(pixel_at(&surface, 1u, 1u)->a == 0u);

    assert(reaper_ui_surface_clear(&surface, (ReaperUiColor){0u, 0u, 0u, 0u}) == REAPER_UI_OK);
    assert(reaper_ui_surface_fill_rect(
        &surface, &rect, &clip, (ReaperUiColor){0u, 255u, 0u, 255u},
        1.0, REAPER_UI_BLEND_NORMAL) == REAPER_UI_OK);
    assert(pixel_at(&surface, 4u, 4u)->g == 255u);
    assert(pixel_at(&surface, 3u, 4u)->a == 0u);
    assert(pixel_at(&surface, 6u, 4u)->a == 0u);

    assert(reaper_ui_surface_clear(&surface, (ReaperUiColor){0u, 0u, 0u, 0u}) == REAPER_UI_OK);
    assert(reaper_ui_surface_fill_rounded_rect(
        &surface, &rounded, NULL, 5.0, (ReaperUiColor){255u, 255u, 255u, 255u},
        1.0, REAPER_UI_BLEND_NORMAL) == REAPER_UI_OK);
    assert(pixel_at(&surface, 0u, 0u)->a == 0u);
    assert(pixel_at(&surface, 6u, 6u)->a == 255u);

    assert(reaper_ui_surface_clear(&surface, (ReaperUiColor){0u, 0u, 0u, 0u}) == REAPER_UI_OK);
    assert(reaper_ui_surface_fill_ellipse(
        &surface, &ellipse, NULL, (ReaperUiColor){0u, 0u, 255u, 255u},
        1.0, REAPER_UI_BLEND_NORMAL) == REAPER_UI_OK);
    assert(pixel_at(&surface, 0u, 0u)->a == 0u);
    assert(pixel_at(&surface, 6u, 6u)->b == 255u);

    assert(reaper_ui_surface_clear(&surface, (ReaperUiColor){0u, 0u, 0u, 0u}) == REAPER_UI_OK);
    assert(reaper_ui_surface_draw_line(
        &surface, &line, NULL, (ReaperUiColor){255u, 255u, 255u, 255u},
        2.0, 1.0, REAPER_UI_BLEND_NORMAL) == REAPER_UI_OK);
    assert(pixel_at(&surface, 4u, 1u)->a > 0u);

    surface.stride_bytes = 1u;
    assert(reaper_ui_surface_validate(&surface, NULL) == REAPER_UI_INVALID_ARGUMENT);
    surface.stride_bytes = 16u * 4u;
    surface.width = REAPER_UI_COMPOSITOR_MAX_DIMENSION + 1u;
    assert(reaper_ui_surface_validate(&surface, NULL) == REAPER_UI_INVALID_ARGUMENT);
}

static void test_alpha_blending_and_modes(void) {
    ReaperUiPremultipliedPixel destination = {0u, 0u, 255u, 255u};
    ReaperUiPremultipliedPixel source = {128u, 0u, 0u, 128u};
    ReaperUiPremultipliedPixel original = destination;
    ReaperUiBlendMode mode;

    assert(reaper_ui_pixel_blend(
        &destination, &source, REAPER_UI_BLEND_NORMAL) == REAPER_UI_OK);
    assert(destination.a == 255u);
    assert(destination.r >= 127u && destination.r <= 129u);
    assert(destination.b >= 126u && destination.b <= 128u);

    for (mode = REAPER_UI_BLEND_MULTIPLY; mode <= REAPER_UI_BLEND_EXCLUSION;
         mode = (ReaperUiBlendMode)((int)mode + 1)) {
        destination = original;
        assert(reaper_ui_pixel_blend(&destination, &source, mode) == REAPER_UI_OK);
        assert(destination.r <= destination.a);
        assert(destination.g <= destination.a);
        assert(destination.b <= destination.a);
    }
    source.r = 200u;
    assert(reaper_ui_pixel_blend(
        &destination, &source, REAPER_UI_BLEND_NORMAL) == REAPER_UI_INVALID_ARGUMENT);
}

static void test_gradient_and_composite(void) {
    uint8_t source_memory[8u * 2u * 4u];
    uint8_t target_memory[8u * 2u * 4u];
    ReaperUiSurface source = {source_memory, 8u, 2u, 8u * 4u};
    ReaperUiSurface target = {target_memory, 8u, 2u, 8u * 4u};
    ReaperUiRect bounds = {0.0, 0.0, 8.0, 2.0};
    ReaperUiGradientStop stops[2] = {
        {0.0, {255u, 0u, 0u, 255u}},
        {1.0, {0u, 0u, 255u, 255u}}
    };
    ReaperUiPremultipliedPixel left;
    ReaperUiPremultipliedPixel right;
    ReaperUiRect clip = {0.0, 0.0, 4.0, 2.0};

    assert(reaper_ui_surface_clear(&source, (ReaperUiColor){0u, 0u, 0u, 0u}) == REAPER_UI_OK);
    assert(reaper_ui_surface_fill_linear_gradient(
        &source, &bounds, NULL, 0.0, 0.0, 8.0, 0.0,
        stops, 2u, 1.0, REAPER_UI_BLEND_NORMAL) == REAPER_UI_OK);
    left = *pixel_at(&source, 0u, 0u);
    right = *pixel_at(&source, 7u, 0u);
    assert(left.r > left.b);
    assert(right.b > right.r);
    assert(reaper_ui_surface_clear(&target, (ReaperUiColor){0u, 0u, 0u, 255u}) == REAPER_UI_OK);
    assert(reaper_ui_surface_composite(
        &target, &source, &clip, 0.5, REAPER_UI_BLEND_SCREEN) == REAPER_UI_OK);
    assert(pixel_at(&target, 0u, 0u)->a == 255u);
    assert(pixel_at(&target, 7u, 0u)->r == 0u);
    stops[1].offset = 0.0;
    assert(reaper_ui_surface_fill_linear_gradient(
        &source, &bounds, NULL, 0.0, 0.0, 8.0, 0.0,
        stops, 2u, 1.0, REAPER_UI_BLEND_NORMAL) == REAPER_UI_INVALID_ARGUMENT);
}

static void test_blur(void) {
    uint8_t memory[7u * 7u * 4u];
    uint8_t scratch[sizeof memory];
    ReaperUiSurface surface = {memory, 7u, 7u, 7u * 4u};
    ReaperUiRect dot = {3.0, 3.0, 1.0, 1.0};

    assert(reaper_ui_surface_clear(&surface, (ReaperUiColor){0u, 0u, 0u, 0u}) == REAPER_UI_OK);
    assert(reaper_ui_surface_fill_rect(
        &surface, &dot, NULL, (ReaperUiColor){255u, 255u, 255u, 255u},
        1.0, REAPER_UI_BLEND_NORMAL) == REAPER_UI_OK);
    assert(reaper_ui_surface_gaussian_blur(
        &surface, scratch, sizeof scratch, 1u,
        REAPER_UI_BLUR_EDGE_CLAMP) == REAPER_UI_OK);
    assert(pixel_at(&surface, 3u, 3u)->a < 255u);
    assert(pixel_at(&surface, 2u, 3u)->a > 0u);
    assert(pixel_at(&surface, 2u, 3u)->r <= pixel_at(&surface, 2u, 3u)->a);
    assert(reaper_ui_surface_gaussian_blur(
        &surface, scratch, sizeof scratch - 1u, 1u,
        REAPER_UI_BLUR_EDGE_CLAMP) == REAPER_UI_BUFFER_TOO_SMALL);
    assert(reaper_ui_surface_gaussian_blur(
        &surface, scratch, sizeof scratch, 17u,
        REAPER_UI_BLUR_EDGE_CLAMP) == REAPER_UI_INVALID_ARGUMENT);
}

static void test_damage_snapping_and_transforms(void) {
    ReaperUiDamageList damage;
    ReaperUiRect first = {0.0, 0.0, 10.0, 10.0};
    ReaperUiRect second = {9.0, 9.0, 10.0, 10.0};
    ReaperUiRect isolated;
    ReaperUiTransform2D transform;
    double coordinate = 0.0;
    double x = 0.0;
    double y = 0.0;
    size_t index;

    assert(reaper_ui_damage_init(&damage, 100u, 100u) == REAPER_UI_OK);
    assert(reaper_ui_damage_add(&damage, &first) == REAPER_UI_OK);
    assert(reaper_ui_damage_add(&damage, &second) == REAPER_UI_OK);
    assert(damage.count == 1u);
    assert(damage.rects[0].width == 19.0 && damage.rects[0].height == 19.0);
    for (index = 0u; index < REAPER_UI_COMPOSITOR_MAX_DAMAGE_RECTS + 1u; ++index) {
        isolated.x = (double)(index % 8u) * 10.0;
        isolated.y = (double)(index / 8u) * 10.0 + 20.0;
        isolated.width = 1.0;
        isolated.height = 1.0;
        assert(reaper_ui_damage_add(&damage, &isolated) == REAPER_UI_OK);
    }
    assert(damage.full_damage == 1 && damage.count == 0u);
    assert(reaper_ui_damage_clear(&damage) == REAPER_UI_OK);
    assert(damage.full_damage == 0 && damage.count == 0u);

    assert(reaper_ui_snap_coordinate(2.2, 1.5, 0, &coordinate) == REAPER_UI_OK);
    assert(coordinate == 3.0);
    assert(reaper_ui_snap_coordinate(2.2, 1.5, 1, &coordinate) == REAPER_UI_OK);
    assert(coordinate == 3.5);
    assert(reaper_ui_snap_coordinate(2.2, 0.0, 0, &coordinate) == REAPER_UI_INVALID_ARGUMENT);

    assert(reaper_ui_transform_identity(&transform) == REAPER_UI_OK);
    assert(reaper_ui_transform_point(&transform, 7.0, -3.0, &x, &y) == REAPER_UI_OK);
    assert(x == 7.0 && y == -3.0);
    transform.m[8] = 0.0;
    assert(reaper_ui_transform_point(&transform, 1.0, 1.0, &x, &y) == REAPER_UI_INVALID_ARGUMENT);
}

static void test_pass_plan(void) {
    ReaperUiPassPlan plan;
    assert(reaper_ui_pass_plan_default(&plan) == REAPER_UI_OK);
    assert(reaper_ui_pass_plan_validate(&plan) == REAPER_UI_OK);
    plan.passes[2] = REAPER_UI_RENDER_PASS_TEXT;
    assert(reaper_ui_pass_plan_validate(&plan) == REAPER_UI_INVALID_ARGUMENT);
}

static void test_scene_adapter(void) {
    uint8_t memory[32u * 32u * 4u];
    ReaperUiSurface surface = {memory, 32u, 32u, 32u * 4u};
    ReaperUiCompositorRenderer adapter;
    ReaperUiScene *scene = NULL;
    ReaperUiNodeDesc panel;
    ReaperUiNodeDesc label;
    ReaperUiNodeDesc image;
    ReaperUiNodeDesc outline;
    uint32_t node_id = 0u;
    HostPaintCounts counts = {0u, 0u};
    const ReaperUiRenderer *renderer;

    assert(reaper_ui_surface_clear(&surface, (ReaperUiColor){0u, 0u, 0u, 0u}) == REAPER_UI_OK);
    assert(reaper_ui_scene_create(32.0, 32.0, 8u, &scene) == REAPER_UI_OK);

    panel = node_description("panel", REAPER_UI_NODE_ROUNDED_RECT, 2.0, 2.0, 20.0, 20.0);
    panel.style.fill = (ReaperUiColor){255u, 230u, 0u, 255u};
    panel.style.corner_radius = 4.0;
    assert(reaper_ui_scene_add_node(scene, &panel, &node_id) == REAPER_UI_OK);

    label = node_description("label", REAPER_UI_NODE_TEXT, 3.0, 3.0, 12.0, 8.0);
    label.text = "DSP";
    assert(reaper_ui_scene_add_node(scene, &label, &node_id) == REAPER_UI_OK);

    image = node_description("meter", REAPER_UI_NODE_IMAGE, 3.0, 13.0, 8.0, 8.0);
    image.asset_key = "assets/meter.svg";
    assert(reaper_ui_scene_add_node(scene, &image, &node_id) == REAPER_UI_OK);

    outline = node_description("outline", REAPER_UI_NODE_ROUNDED_RECT, 24.0, 2.0, 6.0, 20.0);
    outline.style.stroke = (ReaperUiColor){255u, 255u, 255u, 255u};
    outline.style.stroke_width = 2.0;
    outline.style.corner_radius = 2.0;
    assert(reaper_ui_scene_add_node(scene, &outline, &node_id) == REAPER_UI_OK);
    assert(reaper_ui_scene_layout(scene, 32.0, 32.0) == REAPER_UI_OK);

    assert(reaper_ui_compositor_renderer_init(
        &adapter, &surface, 1.0, NULL, REAPER_UI_BLEND_NORMAL,
        host_text, host_image, &counts) == REAPER_UI_OK);
    renderer = reaper_ui_compositor_renderer_backend(&adapter);
    assert(renderer != NULL);
    assert(reaper_ui_scene_render(scene, renderer) == REAPER_UI_OK);
    assert(counts.text_calls == 1u && counts.image_calls == 1u);
    assert(pixel_at(&surface, 8u, 8u)->r > 0u);
    assert(pixel_at(&surface, 8u, 8u)->r <= pixel_at(&surface, 8u, 8u)->a);
    assert(pixel_at(&surface, 24u, 10u)->a > 0u);
    assert(pixel_at(&surface, 27u, 10u)->a == 0u);

    assert(reaper_ui_compositor_renderer_init(
        &adapter, &surface, 1.0, NULL, REAPER_UI_BLEND_NORMAL,
        NULL, host_image, &counts) == REAPER_UI_OK);
    assert(reaper_ui_scene_render(scene, reaper_ui_compositor_renderer_backend(&adapter)) ==
           REAPER_UI_RENDERER_ERROR);
    reaper_ui_scene_destroy(scene);
}

int main(void) {
    test_surface_and_shapes();
    test_alpha_blending_and_modes();
    test_gradient_and_composite();
    test_blur();
    test_damage_snapping_and_transforms();
    test_pass_plan();
    test_scene_adapter();
    puts("Reaper UI compositor v1 tests passed.");
    return 0;
}
