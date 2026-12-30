#ifdef NDEBUG
#undef NDEBUG
#endif

#include "reaper/graphics_renderer.h"
#include "reaper/memory.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

enum {
    SURFACE_WIDTH = 32,
    SURFACE_HEIGHT = 32,
    EDGE_CAPACITY = 128
};

#define ARENA_CAPACITY (32u * 1024u)

static uint8_t pixel_channel(const uint8_t *pixels, size_t x, size_t y,
                             size_t channel) {
    return pixels[(y * SURFACE_WIDTH + x) * 4u + channel];
}

int main(void) {
    _Alignas(16) uint8_t arena_storage[ARENA_CAPACITY];
    ReaperArena arena = {0};
    ReaperArenaStats stats;
    ReaperGraphicsRenderer renderer;
    ReaperGraphicsSurface surface;
    ReaperGraphicsScratch scratch;
    ReaperGraphicsPaint paint = {0};
    const ReaperGraphicsColor transparent = {0.0f, 0.0f, 0.0f, 0.0f};
    const ReaperGraphicsColor red = {1.0f, 0.0f, 0.0f, 1.0f};
    ReaperGraphicsRect rectangle = {4.0f, 5.0f, 16.0f, 12.0f};
    ReaperGraphicsRect invalid_rectangle = {1.0f, 1.0f, -1.0f, 2.0f};
    uint8_t *pixels = NULL;
    ReaperGraphicsEdge *edges = NULL;
    ReaperGraphicsIntersection *intersections = NULL;
    uint8_t *coverage = NULL;
    size_t used_before_render;

    assert(reaper_arena_init(&arena, arena_storage, sizeof(arena_storage)) ==
           REAPER_MEMORY_OK);

    assert(reaper_arena_alloc(&arena,
        SURFACE_WIDTH * SURFACE_HEIGHT * 4u, 16u, (void **)&pixels) ==
        REAPER_MEMORY_OK);
    assert(reaper_arena_alloc(&arena,
        EDGE_CAPACITY * sizeof(*edges), _Alignof(ReaperGraphicsEdge),
        (void **)&edges) == REAPER_MEMORY_OK);
    assert(reaper_arena_alloc(&arena,
        EDGE_CAPACITY * sizeof(*intersections),
        _Alignof(ReaperGraphicsIntersection),
        (void **)&intersections) == REAPER_MEMORY_OK);
    assert(reaper_arena_alloc(&arena, SURFACE_WIDTH, 1u,
        (void **)&coverage) == REAPER_MEMORY_OK);

    surface.pixels = pixels;
    surface.width = SURFACE_WIDTH;
    surface.height = SURFACE_HEIGHT;
    surface.stride_bytes = SURFACE_WIDTH * 4u;
    surface.byte_count = SURFACE_WIDTH * SURFACE_HEIGHT * 4u;
    surface.format = REAPER_GRAPHICS_RGBA8_PREMULTIPLIED;

    scratch.edges = edges;
    scratch.edge_capacity = EDGE_CAPACITY;
    scratch.intersections = intersections;
    scratch.intersection_capacity = EDGE_CAPACITY;
    scratch.coverage = coverage;
    scratch.coverage_capacity = SURFACE_WIDTH;

    assert(reaper_graphics_renderer_init(&renderer, surface, scratch));
    assert(reaper_graphics_clear(&renderer, transparent));

    paint.kind = REAPER_GRAPHICS_PAINT_SOLID;
    paint.color = red;
    used_before_render = arena.used;

    assert(reaper_graphics_fill_rect(&renderer, rectangle, &paint));
    assert(arena.used == used_before_render);
    assert(pixel_channel(pixels, 8u, 8u, 0u) == 255u);
    assert(pixel_channel(pixels, 8u, 8u, 3u) == 255u);
    assert(pixel_channel(pixels, 1u, 1u, 3u) == 0u);
    assert(!reaper_graphics_fill_rect(&renderer, invalid_rectangle, &paint));

    assert(reaper_arena_get_stats(&arena, &stats) == REAPER_MEMORY_OK);
    assert(stats.used == arena.used);
    assert(stats.peak_used >= stats.used);
    assert(stats.available + stats.used == stats.capacity);

    assert(reaper_arena_reset_secure(&arena) == REAPER_MEMORY_OK);
    for (size_t index = 0u; index < SURFACE_WIDTH * SURFACE_HEIGHT * 4u;
         ++index) {
        assert(pixels[index] == 0u);
    }
    assert(reaper_arena_destroy_secure(&arena) == REAPER_MEMORY_OK);

    puts("Reaper sovereign API bootstrap conformance passed");
    return 0;
}
