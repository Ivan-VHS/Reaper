#ifndef REAPER_GRAPHICS_BOOTSTRAP_H
#define REAPER_GRAPHICS_BOOTSTRAP_H

#include "reaper/graphics_renderer.h"
#include "reaper/memory.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_GRAPHICS_BOOTSTRAP_ABI_VERSION UINT32_C(1)

typedef enum {
    REAPER_GRAPHICS_BOOTSTRAP_OK = 0,
    REAPER_GRAPHICS_BOOTSTRAP_INVALID_ARGUMENT,
    REAPER_GRAPHICS_BOOTSTRAP_OVERFLOW,
    REAPER_GRAPHICS_BOOTSTRAP_ARENA_FAILURE,
    REAPER_GRAPHICS_BOOTSTRAP_RENDERER_FAILURE,
    REAPER_GRAPHICS_BOOTSTRAP_BUSY
} ReaperGraphicsBootstrapStatus;

/*
 * A bootstrap renderer owns no heap memory. Its surface and scratch buffers
 * are allocated from the supplied ReaperArena. The struct must be fresh or
 * previously destroyed before init. Destroy is LIFO: it refuses to rewind
 * the arena if later allocations have been made after this renderer.
 */
typedef struct {
    ReaperGraphicsRenderer renderer;
    ReaperArena *arena;
    ReaperArenaMark allocation_mark;
    size_t end_used;
    uint32_t abi_version;
} ReaperGraphicsBootstrap;

ReaperGraphicsBootstrapStatus reaper_graphics_bootstrap_init(
    ReaperGraphicsBootstrap *bootstrap,
    ReaperArena *arena,
    size_t width,
    size_t height,
    ReaperGraphicsPixelFormat format,
    size_t edge_capacity
);

/* secure != 0 wipes the renderer's arena allocation before rewinding it. */
ReaperGraphicsBootstrapStatus reaper_graphics_bootstrap_destroy(
    ReaperGraphicsBootstrap *bootstrap,
    int secure
);

#ifdef __cplusplus
}
#endif

#endif
