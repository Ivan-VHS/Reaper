#ifdef NDEBUG
#undef NDEBUG
#endif

#include "reaper/graphics_bootstrap.h"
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

static void test_arena_backed_renderer(void) {
    _Alignas(16) uint8_t arena_storage[ARENA_CAPACITY];
    ReaperArena arena = {0};
    ReaperArenaStats stats;
    ReaperArenaMark tail_mark;
    ReaperGraphicsBootstrap bootstrap = {0};
    ReaperGraphicsPaint paint = {0};
    const ReaperGraphicsColor red = {1.0f, 0.0f, 0.0f, 1.0f};
    ReaperGraphicsRect rectangle = {4.0f, 5.0f, 16.0f, 12.0f};
    ReaperGraphicsRect invalid_rectangle = {1.0f, 1.0f, -1.0f, 2.0f};
    uint8_t *pixels;
    uint8_t *tail = NULL;
    size_t used_before_render;

    assert(reaper_arena_init(&arena, arena_storage, sizeof(arena_storage)) ==
           REAPER_MEMORY_OK);
    assert(reaper_graphics_bootstrap_init(&bootstrap, &arena,
        SURFACE_WIDTH, SURFACE_HEIGHT, REAPER_GRAPHICS_RGBA8_PREMULTIPLIED,
        EDGE_CAPACITY) == REAPER_GRAPHICS_BOOTSTRAP_OK);

    pixels = bootstrap.renderer.surface.pixels;
    assert(reaper_arena_get_stats(&arena, &stats) == REAPER_MEMORY_OK);
    used_before_render = stats.used;
    paint.kind = REAPER_GRAPHICS_PAINT_SOLID;
    paint.color = red;

    assert(reaper_graphics_fill_rect(&bootstrap.renderer, rectangle, &paint));
    assert(reaper_arena_get_stats(&arena, &stats) == REAPER_MEMORY_OK);
    assert(stats.used == used_before_render);
    assert(pixel_channel(pixels, 8u, 8u, 0u) == 255u);
    assert(pixel_channel(pixels, 8u, 8u, 3u) == 255u);
    assert(pixel_channel(pixels, 1u, 1u, 3u) == 0u);
    assert(!reaper_graphics_fill_rect(
        &bootstrap.renderer, invalid_rectangle, &paint));

    assert(reaper_arena_get_stats(&arena, &stats) == REAPER_MEMORY_OK);
    assert(stats.used == used_before_render);
    assert(stats.peak_used >= stats.used);
    assert(stats.available + stats.used == stats.capacity);

    /* Destruction must not invalidate allocations made after the renderer. */
    assert(reaper_arena_mark(&arena, &tail_mark) == REAPER_MEMORY_OK);
    assert(reaper_arena_alloc(&arena, 16u, 8u, (void **)&tail) ==
           REAPER_MEMORY_OK);
    assert(reaper_graphics_bootstrap_destroy(&bootstrap, 1) ==
           REAPER_GRAPHICS_BOOTSTRAP_BUSY);
    assert(reaper_arena_rewind(&arena, tail_mark, 1) == REAPER_MEMORY_OK);

    assert(reaper_graphics_bootstrap_destroy(&bootstrap, 1) ==
           REAPER_GRAPHICS_BOOTSTRAP_OK);
    for (size_t index = 0u; index < SURFACE_WIDTH * SURFACE_HEIGHT * 4u;
         ++index) {
        assert(pixels[index] == 0u);
    }
    assert(reaper_arena_get_stats(&arena, &stats) == REAPER_MEMORY_OK);
    assert(stats.used == 0u);
    assert(reaper_arena_destroy_secure(&arena) == REAPER_MEMORY_OK);
}

static void test_failed_bootstrap_rolls_back(void) {
    _Alignas(16) uint8_t storage[64];
    ReaperArena arena = {0};
    ReaperArenaStats stats;
    ReaperGraphicsBootstrap bootstrap = {0};

    assert(reaper_arena_init(&arena, storage, sizeof(storage)) ==
           REAPER_MEMORY_OK);
    assert(reaper_graphics_bootstrap_init(&bootstrap, &arena,
        SURFACE_WIDTH, SURFACE_HEIGHT, REAPER_GRAPHICS_RGBA8_PREMULTIPLIED,
        EDGE_CAPACITY) == REAPER_GRAPHICS_BOOTSTRAP_ARENA_FAILURE);
    assert(reaper_arena_get_stats(&arena, &stats) == REAPER_MEMORY_OK);
    assert(stats.used == 0u);
    assert(stats.allocation_count == 0u);

    assert(reaper_graphics_bootstrap_init(&bootstrap, &arena,
        0u, SURFACE_HEIGHT, REAPER_GRAPHICS_RGBA8_PREMULTIPLIED,
        EDGE_CAPACITY) == REAPER_GRAPHICS_BOOTSTRAP_INVALID_ARGUMENT);
    assert(reaper_graphics_bootstrap_init(&bootstrap, &arena,
        SIZE_MAX, 2u, REAPER_GRAPHICS_RGBA8_PREMULTIPLIED,
        EDGE_CAPACITY) == REAPER_GRAPHICS_BOOTSTRAP_OVERFLOW);
    assert(reaper_arena_destroy_secure(&arena) == REAPER_MEMORY_OK);
}

int main(void) {
    test_arena_backed_renderer();
    test_failed_bootstrap_rolls_back();
    puts("Reaper sovereign API bootstrap conformance passed");
    return 0;
}
