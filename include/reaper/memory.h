#ifndef REAPER_MEMORY_H
#define REAPER_MEMORY_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_MEMORY_ABI_VERSION UINT32_C(1)

typedef enum {
    REAPER_MEMORY_OK = 0,
    REAPER_MEMORY_INVALID_ARGUMENT,
    REAPER_MEMORY_INVALID_STATE,
    REAPER_MEMORY_OUT_OF_RANGE,
    REAPER_MEMORY_OVERFLOW,
    REAPER_MEMORY_CAPACITY_EXCEEDED,
    REAPER_MEMORY_OUT_OF_MEMORY,
    REAPER_MEMORY_STALE_MARK,
    REAPER_MEMORY_READ_ONLY
} ReaperMemoryStatus;

typedef enum {
    REAPER_MEMORY_TYPE_INVALID = 0,
    REAPER_MEMORY_TYPE_U8,
    REAPER_MEMORY_TYPE_I8,
    REAPER_MEMORY_TYPE_U16,
    REAPER_MEMORY_TYPE_I16,
    REAPER_MEMORY_TYPE_U32,
    REAPER_MEMORY_TYPE_I32,
    REAPER_MEMORY_TYPE_U64,
    REAPER_MEMORY_TYPE_I64,
    REAPER_MEMORY_TYPE_F32,
    REAPER_MEMORY_TYPE_F64,
    REAPER_MEMORY_TYPE_BYTES
} ReaperMemoryType;

enum {
    REAPER_MEMORY_VIEW_READ_ONLY = UINT32_C(1) << 0
};

typedef struct {
    void *data;
    size_t count;
    size_t element_size;
    size_t stride_bytes;
    size_t extent_bytes;
    ReaperMemoryType type;
    uint32_t flags;
} ReaperMemoryView;

typedef struct {
    void *user_data;
    void *(*allocate)(void *user_data, size_t size);
    void (*deallocate)(void *user_data, void *pointer);
} ReaperMemoryAllocator;

/*
 * Public so callers can place an arena in caller-owned storage without a
 * second allocation. Treat fields as private; use the functions below.
 */
typedef struct ReaperArena {
    unsigned char *storage;
    size_t capacity;
    size_t used;
    size_t peak_used;
    size_t allocation_count;
    ReaperMemoryAllocator allocator;
    uint64_t epoch;
    uint32_t owns_storage;
    uint32_t state;
} ReaperArena;

typedef struct {
    const ReaperArena *owner;
    size_t used;
    size_t allocation_count;
    uint64_t epoch;
} ReaperArenaMark;

typedef struct {
    size_t capacity;
    size_t used;
    size_t available;
    size_t peak_used;
    size_t allocation_count;
} ReaperArenaStats;

size_t reaper_memory_type_size(ReaperMemoryType type);
const char *reaper_memory_status_string(ReaperMemoryStatus status);

/* Views borrow their backing storage and never retain or free it. */
ReaperMemoryStatus reaper_memory_view_init(
    ReaperMemoryView *out, void *data, size_t count, ReaperMemoryType type,
    size_t stride_bytes, size_t extent_bytes, uint32_t flags);
ReaperMemoryStatus reaper_memory_view_validate(const ReaperMemoryView *view);
ReaperMemoryStatus reaper_memory_view_slice(
    const ReaperMemoryView *source, size_t first, size_t count,
    ReaperMemoryView *out);
ReaperMemoryStatus reaper_memory_view_read(
    const ReaperMemoryView *view, size_t index, void *out, size_t out_size);
ReaperMemoryStatus reaper_memory_view_write(
    ReaperMemoryView *view, size_t index, const void *value, size_t value_size);

/*
 * init() uses caller-owned storage and never allocates. The arena object
 * must be fresh or previously destroyed; init/create must not overwrite a
 * live arena or release storage owned by an earlier initialization.
 */
ReaperMemoryStatus reaper_arena_init(
    ReaperArena *arena, void *storage, size_t capacity);
/* create() owns its storage and uses the supplied allocator or malloc/free. */
ReaperMemoryStatus reaper_arena_create(
    ReaperArena *arena, size_t capacity,
    const ReaperMemoryAllocator *allocator);
/* Zero-sized requests and non-power-of-two alignments are rejected. */
ReaperMemoryStatus reaper_arena_alloc(
    ReaperArena *arena, size_t size, size_t alignment, void **out);
ReaperMemoryStatus reaper_arena_mark(
    const ReaperArena *arena, ReaperArenaMark *out);
ReaperMemoryStatus reaper_arena_rewind(
    ReaperArena *arena, ReaperArenaMark mark, int clear_released);
ReaperMemoryStatus reaper_arena_get_stats(
    const ReaperArena *arena, ReaperArenaStats *out);
ReaperMemoryStatus reaper_arena_reset(ReaperArena *arena);
/* Wipes the arena high-water range before invalidating its allocations. */
ReaperMemoryStatus reaper_arena_reset_secure(ReaperArena *arena);
ReaperMemoryStatus reaper_arena_destroy(ReaperArena *arena);
/* Wipes owned or caller-provided storage through peak_used before destroy. */
ReaperMemoryStatus reaper_arena_destroy_secure(ReaperArena *arena);

#ifdef __cplusplus
}
#endif

#endif
