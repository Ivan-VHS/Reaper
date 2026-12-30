#include "reaper/graphics_renderer.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define WIDTH 64u
#define HEIGHT 64u
#define PIXEL_STRIDE (WIDTH * 4u)
#define EDGE_CAPACITY 8192u

typedef struct {
    uint8_t pixels[HEIGHT * PIXEL_STRIDE];
    ReaperGraphicsEdge edges[EDGE_CAPACITY];
    ReaperGraphicsIntersection intersections[EDGE_CAPACITY];
    uint8_t coverage[WIDTH];
    ReaperGraphicsRenderer renderer;
} Fixture;

static const ReaperGraphicsColor transparent = {0.0f, 0.0f, 0.0f, 0.0f};
static const ReaperGraphicsColor black = {0.0f, 0.0f, 0.0f, 1.0f};
static const ReaperGraphicsColor red = {1.0f, 0.0f, 0.0f, 1.0f};
static const ReaperGraphicsColor blue = {0.0f, 0.0f, 1.0f, 1.0f};

static ReaperGraphicsPaint solid(ReaperGraphicsColor color) {
    ReaperGraphicsPaint paint;
    memset(&paint, 0, sizeof(paint));
    paint.kind = REAPER_GRAPHICS_PAINT_SOLID;
    paint.color = color;
    return paint;
}

static void fixture_init(Fixture *fixture) {
    const ReaperGraphicsSurface surface = {
        fixture->pixels, WIDTH, HEIGHT, PIXEL_STRIDE,
        sizeof(fixture->pixels), REAPER_GRAPHICS_RGBA8_PREMULTIPLIED
    };
    const ReaperGraphicsScratch scratch = {
        fixture->edges, EDGE_CAPACITY,
        fixture->intersections, EDGE_CAPACITY,
        fixture->coverage, WIDTH
    };
    assert(reaper_graphics_renderer_init(
        &fixture->renderer, surface, scratch));
    assert(reaper_graphics_clear(&fixture->renderer, transparent));
}

static uint8_t pixel_channel(
    const Fixture *fixture,
    size_t x,
    size_t y,
    size_t channel
) {
    return fixture->pixels[y * PIXEL_STRIDE + x * 4u + channel];
}

static void test_surface_contract(void) {
    Fixture fixture;
    ReaperGraphicsSurface invalid = {
        NULL, WIDTH, HEIGHT, PIXEL_STRIDE, 0u,
        REAPER_GRAPHICS_RGBA8_PREMULTIPLIED
    };
    ReaperGraphicsScratch scratch;
    memset(&scratch, 0, sizeof(scratch));
    assert(!reaper_graphics_renderer_init(
        &fixture.renderer, invalid, scratch));

    invalid.pixels = fixture.pixels;
    invalid.byte_count = sizeof(fixture.pixels) - 1u;
    assert(!reaper_graphics_renderer_init(
        &fixture.renderer, invalid, scratch));
    fixture_init(&fixture);
}

static void test_vector_fills_and_curves(void) {
    Fixture fixture;
    ReaperGraphicsPaint red_paint = solid(red);
    ReaperGraphicsRect rect = {8.0f, 8.0f, 24.0f, 20.0f};
    ReaperGraphicsRect round_rect = {36.0f, 8.0f, 20.0f, 20.0f};
    ReaperGraphicsRect ellipse = {8.0f, 36.0f, 24.0f, 20.0f};
    fixture_init(&fixture);

    assert(reaper_graphics_fill_rect(&fixture.renderer, rect, &red_paint));
    assert(pixel_channel(&fixture, 16u, 16u, 0u) == 255u);
    assert(pixel_channel(&fixture, 16u, 16u, 3u) == 255u);
    assert(pixel_channel(&fixture, 2u, 2u, 3u) == 0u);

    assert(reaper_graphics_fill_round_rect(
        &fixture.renderer, round_rect, 7.0f, &red_paint));
    assert(pixel_channel(&fixture, 46u, 18u, 3u) == 255u);
    assert(pixel_channel(&fixture, 36u, 8u, 3u) < 255u);

    assert(reaper_graphics_fill_ellipse(
        &fixture.renderer, ellipse, &red_paint));
    assert(pixel_channel(&fixture, 20u, 46u, 3u) == 255u);
    assert(pixel_channel(&fixture, 8u, 36u, 3u) < 255u);

    {
        const ReaperGraphicsPathCommand path[] = {
            {REAPER_GRAPHICS_PATH_MOVE_TO, 34.0f, 40.0f, 0, 0, 0, 0},
            {REAPER_GRAPHICS_PATH_CUBIC_TO,
                60.0f, 40.0f, 60.0f, 60.0f, 34.0f, 60.0f},
            {REAPER_GRAPHICS_PATH_LINE_TO, 34.0f, 40.0f, 0, 0, 0, 0},
            {REAPER_GRAPHICS_PATH_CLOSE, 0, 0, 0, 0, 0, 0}
        };
        assert(reaper_graphics_fill_path(&fixture.renderer, path,
            sizeof(path) / sizeof(path[0]),
            REAPER_GRAPHICS_FILL_NON_ZERO, &red_paint));
        assert(pixel_channel(&fixture, 42u, 50u, 3u) == 255u);
    }
}

static void test_fill_rules_and_invalid_paths(void) {
    Fixture fixture;
    ReaperGraphicsPaint red_paint = solid(red);
    const ReaperGraphicsPathCommand ring[] = {
        {REAPER_GRAPHICS_PATH_MOVE_TO, 4.0f, 4.0f, 0, 0, 0, 0},
        {REAPER_GRAPHICS_PATH_LINE_TO, 60.0f, 4.0f, 0, 0, 0, 0},
        {REAPER_GRAPHICS_PATH_LINE_TO, 60.0f, 60.0f, 0, 0, 0, 0},
        {REAPER_GRAPHICS_PATH_LINE_TO, 4.0f, 60.0f, 0, 0, 0, 0},
        {REAPER_GRAPHICS_PATH_CLOSE, 0, 0, 0, 0, 0, 0},
        {REAPER_GRAPHICS_PATH_MOVE_TO, 20.0f, 20.0f, 0, 0, 0, 0},
        {REAPER_GRAPHICS_PATH_LINE_TO, 44.0f, 20.0f, 0, 0, 0, 0},
        {REAPER_GRAPHICS_PATH_LINE_TO, 44.0f, 44.0f, 0, 0, 0, 0},
        {REAPER_GRAPHICS_PATH_LINE_TO, 20.0f, 44.0f, 0, 0, 0, 0},
        {REAPER_GRAPHICS_PATH_CLOSE, 0, 0, 0, 0, 0, 0}
    };
    const ReaperGraphicsPathCommand malformed[] = {
        {REAPER_GRAPHICS_PATH_LINE_TO, 4.0f, 4.0f, 0, 0, 0, 0}
    };
    fixture_init(&fixture);

    assert(reaper_graphics_fill_path(&fixture.renderer, ring,
        sizeof(ring) / sizeof(ring[0]),
        REAPER_GRAPHICS_FILL_EVEN_ODD, &red_paint));
    assert(pixel_channel(&fixture, 10u, 10u, 3u) == 255u);
    assert(pixel_channel(&fixture, 32u, 32u, 3u) == 0u);

    assert(!reaper_graphics_fill_path(&fixture.renderer, malformed, 1u,
        REAPER_GRAPHICS_FILL_NON_ZERO, &red_paint));
    assert(pixel_channel(&fixture, 10u, 10u, 3u) == 255u);
}

static void test_gradient_transform_and_clipping(void) {
    Fixture fixture;
    const ReaperGraphicsGradientStop stops[] = {
        {0.0f, {0.0f, 0.0f, 0.0f, 1.0f}},
        {1.0f, {1.0f, 1.0f, 1.0f, 1.0f}}
    };
    ReaperGraphicsPaint gradient;
    ReaperGraphicsRect rect = {0.0f, 0.0f, 32.0f, 8.0f};
    ReaperGraphicsTransform translate = {1, 0, 0, 1, 16, 16};

    fixture_init(&fixture);
    memset(&gradient, 0, sizeof(gradient));
    gradient.kind = REAPER_GRAPHICS_PAINT_LINEAR;
    gradient.x0 = 0.0f;
    gradient.y0 = 0.0f;
    gradient.x1 = 32.0f;
    gradient.y1 = 0.0f;
    gradient.stops = stops;
    gradient.stop_count = 2u;
    gradient.spread = REAPER_GRAPHICS_SPREAD_PAD;
    assert(reaper_graphics_fill_rect(&fixture.renderer, rect, &gradient));
    assert(pixel_channel(&fixture, 1u, 2u, 0u) <
        pixel_channel(&fixture, 30u, 2u, 0u));

    assert(reaper_graphics_save(&fixture.renderer));
    assert(reaper_graphics_concat_transform(&fixture.renderer, translate));
    assert(reaper_graphics_clip_rect(&fixture.renderer, 16, 16, 20, 24));
    rect.x = 0.0f;
    rect.y = 0.0f;
    rect.width = 12.0f;
    rect.height = 12.0f;
    {
        ReaperGraphicsPaint blue_paint = solid(blue);
        assert(reaper_graphics_fill_rect(
            &fixture.renderer, rect, &blue_paint));
    }
    assert(pixel_channel(&fixture, 18u, 18u, 2u) == 255u);
    assert(pixel_channel(&fixture, 21u, 18u, 3u) == 0u);
    assert(reaper_graphics_restore(&fixture.renderer));
    assert(!reaper_graphics_restore(&fixture.renderer));
}

static void test_stroke_and_blending(void) {
    Fixture fixture;
    ReaperGraphicsPaint red_paint = solid(red);
    ReaperGraphicsPaint blue_paint = solid(blue);
    fixture_init(&fixture);

    assert(reaper_graphics_draw_line(
        &fixture.renderer, 8.0f, 20.0f, 48.0f, 20.0f,
        4.0f, &red_paint));
    assert(pixel_channel(&fixture, 24u, 20u, 0u) == 255u);
    assert(pixel_channel(&fixture, 24u, 17u, 3u) == 0u);

    assert(reaper_graphics_set_opacity(&fixture.renderer, 0.5f));
    assert(reaper_graphics_fill_rect(&fixture.renderer,
        (ReaperGraphicsRect){16.0f, 28.0f, 16.0f, 16.0f}, &blue_paint));
    assert(pixel_channel(&fixture, 20u, 32u, 3u) >= 127u &&
        pixel_channel(&fixture, 20u, 32u, 3u) <= 128u);
    assert(reaper_graphics_set_opacity(&fixture.renderer, 1.0f));
    assert(reaper_graphics_set_blend_mode(
        &fixture.renderer, REAPER_GRAPHICS_BLEND_SCREEN));
    assert(reaper_graphics_fill_rect(&fixture.renderer,
        (ReaperGraphicsRect){20.0f, 32.0f, 8.0f, 8.0f}, &red_paint));
    assert(pixel_channel(&fixture, 22u, 34u, 0u) == 255u);
    assert(pixel_channel(&fixture, 22u, 34u, 2u) >= 127u &&
        pixel_channel(&fixture, 22u, 34u, 2u) <= 128u);
}

static void test_image_and_glyph_masks(void) {
    Fixture fixture;
    const uint8_t image_pixels[] = {
        255, 0, 0, 255, 0, 255, 0, 255,
        0, 0, 255, 255, 255, 255, 255, 255
    };
    const uint8_t glyph_alpha[] = {255u, 96u};
    const ReaperGraphicsImage image = {
        image_pixels, 2u, 2u, 8u, sizeof(image_pixels),
        REAPER_GRAPHICS_RGBA8_PREMULTIPLIED
    };
    const ReaperGraphicsGlyphMask glyph = {
        glyph_alpha, 2u, 1u, 2u, sizeof(glyph_alpha), 8.0f, 8.0f
    };

    fixture_init(&fixture);
    {
        const ReaperGraphicsImage alias = {
            fixture.pixels, 2u, 2u, 8u, sizeof(image_pixels),
            REAPER_GRAPHICS_RGBA8_PREMULTIPLIED
        };
        assert(!reaper_graphics_draw_image(&fixture.renderer, &alias,
            (ReaperGraphicsRect){0.0f, 0.0f, 8.0f, 8.0f},
            REAPER_GRAPHICS_SAMPLE_NEAREST));
    }
    assert(reaper_graphics_draw_image(&fixture.renderer, &image,
        (ReaperGraphicsRect){0.0f, 0.0f, 8.0f, 8.0f},
        REAPER_GRAPHICS_SAMPLE_NEAREST));
    assert(pixel_channel(&fixture, 1u, 1u, 0u) == 255u);
    assert(pixel_channel(&fixture, 6u, 1u, 1u) == 255u);
    assert(pixel_channel(&fixture, 1u, 6u, 2u) == 255u);

    assert(reaper_graphics_draw_glyph_masks(
        &fixture.renderer, &glyph, 1u, black));
    assert(pixel_channel(&fixture, 8u, 8u, 3u) == 255u);
    assert(pixel_channel(&fixture, 9u, 8u, 0u) < 255u);
    assert(pixel_channel(&fixture, 9u, 8u, 0u) > 0u);
    assert(pixel_channel(&fixture, 9u, 8u, 3u) == 255u);
}

int main(void) {
    test_surface_contract();
    test_vector_fills_and_curves();
    test_fill_rules_and_invalid_paths();
    test_gradient_transform_and_clipping();
    test_stroke_and_blending();
    test_image_and_glyph_masks();
    puts("Reaper graphics renderer tests passed.");
    return 0;
}
