#include "reaper/graphics_bootstrap.h"

#include <limits.h>
#include <string.h>

static ReaperGraphicsBootstrapStatus rewind_failed_init(
    ReaperGraphicsBootstrap *bootstrap,
    ReaperArena *arena,
    ReaperArenaMark mark,
    ReaperGraphicsBootstrapStatus result
) {
    (void)reaper_arena_rewind(arena, mark, 1);
    memset(bootstrap, 0, sizeof(*bootstrap));
    return result;
}

ReaperGraphicsBootstrapStatus reaper_graphics_bootstrap_init(
    ReaperGraphicsBootstrap *bootstrap,
    ReaperArena *arena,
    size_t width,
    size_t height,
    ReaperGraphicsPixelFormat format,
    size_t edge_capacity
) {
    ReaperArenaMark mark;
    ReaperGraphicsSurface surface = {0};
    ReaperGraphicsScratch scratch = {0};
    ReaperGraphicsColor clear_color = {0.0f, 0.0f, 0.0f, 0.0f};
    ReaperArenaStats arena_stats;
    uint8_t *pixels = NULL;
    ReaperGraphicsEdge *edges = NULL;
    ReaperGraphicsIntersection *intersections = NULL;
    uint8_t *coverage = NULL;
    size_t pixel_count;
    size_t pixel_bytes;

    if (bootstrap == NULL || arena == NULL || width == 0u || height == 0u ||
        edge_capacity == 0u) {
        return REAPER_GRAPHICS_BOOTSTRAP_INVALID_ARGUMENT;
    }
    if (width > (size_t)INT32_MAX || height > (size_t)INT32_MAX ||
        width > SIZE_MAX / height) {
        return REAPER_GRAPHICS_BOOTSTRAP_OVERFLOW;
    }

    pixel_count = width * height;
    if (pixel_count > SIZE_MAX / 4u || width > SIZE_MAX / 4u ||
        edge_capacity > SIZE_MAX / sizeof(*edges) ||
        edge_capacity > SIZE_MAX / sizeof(*intersections)) {
        return REAPER_GRAPHICS_BOOTSTRAP_OVERFLOW;
    }
    pixel_bytes = pixel_count * 4u;

    memset(bootstrap, 0, sizeof(*bootstrap));
    if (reaper_arena_mark(arena, &mark) != REAPER_MEMORY_OK) {
        return REAPER_GRAPHICS_BOOTSTRAP_ARENA_FAILURE;
    }

    if (reaper_arena_alloc(arena, pixel_bytes, 16u, (void **)&pixels) !=
            REAPER_MEMORY_OK ||
        reaper_arena_alloc(arena, edge_capacity * sizeof(*edges),
            _Alignof(ReaperGraphicsEdge), (void **)&edges) != REAPER_MEMORY_OK ||
        reaper_arena_alloc(arena, edge_capacity * sizeof(*intersections),
            _Alignof(ReaperGraphicsIntersection), (void **)&intersections) !=
                REAPER_MEMORY_OK ||
        reaper_arena_alloc(arena, width, 1u, (void **)&coverage) !=
            REAPER_MEMORY_OK) {
        return rewind_failed_init(bootstrap, arena, mark,
            REAPER_GRAPHICS_BOOTSTRAP_ARENA_FAILURE);
    }

    surface.pixels = pixels;
    surface.width = width;
    surface.height = height;
    surface.stride_bytes = width * 4u;
    surface.byte_count = pixel_bytes;
    surface.format = format;

    scratch.edges = edges;
    scratch.edge_capacity = edge_capacity;
    scratch.intersections = intersections;
    scratch.intersection_capacity = edge_capacity;
    scratch.coverage = coverage;
    scratch.coverage_capacity = width;

    if (!reaper_graphics_renderer_init(&bootstrap->renderer, surface, scratch) ||
        !reaper_graphics_clear(&bootstrap->renderer, clear_color)) {
        return rewind_failed_init(bootstrap, arena, mark,
            REAPER_GRAPHICS_BOOTSTRAP_RENDERER_FAILURE);
    }

    if (reaper_arena_get_stats(arena, &arena_stats) != REAPER_MEMORY_OK) {
        return rewind_failed_init(bootstrap, arena, mark,
            REAPER_GRAPHICS_BOOTSTRAP_ARENA_FAILURE);
    }

    bootstrap->arena = arena;
    bootstrap->allocation_mark = mark;
    bootstrap->end_used = arena_stats.used;
    bootstrap->abi_version = REAPER_GRAPHICS_BOOTSTRAP_ABI_VERSION;
    return REAPER_GRAPHICS_BOOTSTRAP_OK;
}

ReaperGraphicsBootstrapStatus reaper_graphics_bootstrap_destroy(
    ReaperGraphicsBootstrap *bootstrap,
    int secure
) {
    ReaperMemoryStatus status;
    ReaperArenaStats arena_stats;

    if (bootstrap == NULL ||
        bootstrap->abi_version != REAPER_GRAPHICS_BOOTSTRAP_ABI_VERSION ||
        bootstrap->arena == NULL) {
        return REAPER_GRAPHICS_BOOTSTRAP_INVALID_ARGUMENT;
    }
    if (reaper_arena_get_stats(bootstrap->arena, &arena_stats) !=
        REAPER_MEMORY_OK) {
        return REAPER_GRAPHICS_BOOTSTRAP_ARENA_FAILURE;
    }
    if (arena_stats.used != bootstrap->end_used) {
        return REAPER_GRAPHICS_BOOTSTRAP_BUSY;
    }

    status = reaper_arena_rewind(
        bootstrap->arena, bootstrap->allocation_mark, secure != 0);
    if (status != REAPER_MEMORY_OK) {
        return REAPER_GRAPHICS_BOOTSTRAP_ARENA_FAILURE;
    }

    memset(bootstrap, 0, sizeof(*bootstrap));
    return REAPER_GRAPHICS_BOOTSTRAP_OK;
}
