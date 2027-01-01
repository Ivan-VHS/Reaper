#include "reaper/memory.h"

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef union {
    max_align_t alignment;
    unsigned char bytes[160];
} TestStorage;

static size_t allocate_calls;
static size_t free_calls;
static int fail_allocation;

static void *test_allocate(void *context, size_t size)
{
    (void)context;
    ++allocate_calls;
    return fail_allocation != 0 ? NULL : malloc(size);
}

static void test_deallocate(void *context, void *pointer)
{
    (void)context;
    ++free_calls;
    free(pointer);
}

static void test_arena_bounds_and_alignment(void)
{
    TestStorage storage;
    ReaperArena arena;
    ReaperArenaStats stats;
    void *first = NULL;
    void *second = NULL;

    memset(&storage, 0xA5, sizeof(storage));
    /* Offset the backing storage so the allocator must compute real padding. */
    assert(reaper_arena_init(&arena, storage.bytes + 1u, sizeof(storage.bytes) - 1u) ==
           REAPER_MEMORY_OK);
    assert(reaper_arena_alloc(&arena, 7u, 16u, &first) == REAPER_MEMORY_OK);
    assert(first != NULL);
    assert(((uintptr_t)first & (uintptr_t)15u) == 0u);
    assert(reaper_arena_alloc(&arena, 9u, 8u, &second) == REAPER_MEMORY_OK);
    assert(second != NULL);
    assert(reaper_arena_get_stats(&arena, &stats) == REAPER_MEMORY_OK);
    assert(stats.used >= 16u);
    assert(stats.peak_used == stats.used);
    assert(stats.allocation_count == 2u);
    assert(stats.available == stats.capacity - stats.used);

    assert(reaper_arena_alloc(&arena, 0u, 8u, &second) ==
           REAPER_MEMORY_INVALID_ARGUMENT);
    assert(second == NULL);
    assert(reaper_arena_alloc(&arena, 1u, 3u, &second) ==
           REAPER_MEMORY_INVALID_ARGUMENT);
    assert(second == NULL);
    assert(reaper_arena_alloc(&arena, sizeof(storage.bytes), 1u, &second) ==
           REAPER_MEMORY_CAPACITY_EXCEEDED);
    assert(second == NULL);
    assert(reaper_arena_reset(&arena) == REAPER_MEMORY_OK);
    assert(reaper_arena_get_stats(&arena, &stats) == REAPER_MEMORY_OK);
    assert(stats.used == 0u);
    assert(stats.peak_used >= 16u);
    assert(reaper_arena_destroy(&arena) == REAPER_MEMORY_OK);

    assert(reaper_arena_init(&arena, &arena, sizeof(arena)) ==
           REAPER_MEMORY_INVALID_ARGUMENT);
    assert(reaper_arena_init(&arena, NULL, 0u) == REAPER_MEMORY_OK);
    assert(reaper_arena_alloc(&arena, 1u, 1u, &first) ==
           REAPER_MEMORY_CAPACITY_EXCEEDED);
    assert(first == NULL);
    assert(reaper_arena_destroy(&arena) == REAPER_MEMORY_OK);
}

static void test_marks_rewind_and_stale_epochs(void)
{
    TestStorage storage;
    ReaperArena arena;
    ReaperArena other;
    ReaperArenaMark mark;
    ReaperArenaMark foreign_mark;
    void *released = NULL;

    memset(&storage, 0x7C, sizeof(storage));
    assert(reaper_arena_init(&arena, storage.bytes, sizeof(storage.bytes)) ==
           REAPER_MEMORY_OK);
    assert(reaper_arena_init(&other, storage.bytes, sizeof(storage.bytes)) ==
           REAPER_MEMORY_OK);
    assert(reaper_arena_alloc(&arena, 12u, 4u, &released) == REAPER_MEMORY_OK);
    assert(reaper_arena_mark(&arena, &mark) == REAPER_MEMORY_OK);
    assert(reaper_arena_mark(&other, &foreign_mark) == REAPER_MEMORY_OK);
    assert(reaper_arena_alloc(&arena, 20u, 4u, &released) == REAPER_MEMORY_OK);
    memset(released, 0xCC, 20u);

    assert(reaper_arena_rewind(&arena, mark, 1) == REAPER_MEMORY_OK);
    for (size_t index = 0u; index < 20u; ++index) {
        assert(((const unsigned char *)released)[index] == 0u);
    }
    assert(reaper_arena_rewind(&arena, foreign_mark, 0) ==
           REAPER_MEMORY_STALE_MARK);
    assert(reaper_arena_rewind(&arena, mark, 2) ==
           REAPER_MEMORY_INVALID_ARGUMENT);

    assert(reaper_arena_reset(&arena) == REAPER_MEMORY_OK);
    assert(reaper_arena_rewind(&arena, mark, 0) == REAPER_MEMORY_STALE_MARK);
    assert(reaper_arena_destroy(&arena) == REAPER_MEMORY_OK);
    assert(reaper_arena_destroy(&other) == REAPER_MEMORY_OK);
}

static void test_secure_wipe(void)
{
    TestStorage storage;
    ReaperArena arena;
    void *memory = NULL;

    memset(&storage, 0xD3, sizeof(storage));
    assert(reaper_arena_init(&arena, storage.bytes, sizeof(storage.bytes)) ==
           REAPER_MEMORY_OK);
    assert(reaper_arena_alloc(&arena, 32u, 8u, &memory) == REAPER_MEMORY_OK);
    memset(memory, 0xB7, 32u);
    assert(reaper_arena_reset_secure(&arena) == REAPER_MEMORY_OK);
    for (size_t index = 0u; index < 32u; ++index) {
        assert(storage.bytes[index] == 0u);
    }

    assert(reaper_arena_alloc(&arena, 24u, 8u, &memory) == REAPER_MEMORY_OK);
    memset(memory, 0x91, 24u);
    assert(reaper_arena_destroy_secure(&arena) == REAPER_MEMORY_OK);
    for (size_t index = 0u; index < 24u; ++index) {
        assert(storage.bytes[index] == 0u);
    }
}

static void test_allocator_failure_and_ownership(void)
{
    ReaperArena arena;
    ReaperMemoryAllocator allocator = {
        .user_data = NULL,
        .allocate = test_allocate,
        .deallocate = test_deallocate
    };
    void *memory = NULL;

    allocate_calls = 0u;
    free_calls = 0u;
    fail_allocation = 1;
    assert(reaper_arena_create(&arena, 64u, &allocator) ==
           REAPER_MEMORY_OUT_OF_MEMORY);
    assert(allocate_calls == 1u);
    assert(free_calls == 0u);

    fail_allocation = 0;
    assert(reaper_arena_create(&arena, 64u, &allocator) == REAPER_MEMORY_OK);
    assert(reaper_arena_alloc(&arena, 16u, 8u, &memory) == REAPER_MEMORY_OK);
    assert(reaper_arena_destroy(&arena) == REAPER_MEMORY_OK);
    assert(free_calls == 1u);
    assert(reaper_arena_destroy(&arena) == REAPER_MEMORY_INVALID_STATE);
}

static void test_typed_strided_views(void)
{
    double values[6] = {1.0, 0.0, 2.0, 0.0, 3.0, 0.0};
    ReaperMemoryView view;
    ReaperMemoryView slice;
    ReaperMemoryView read_only;
    double actual = 0.0;
    double replacement = 4.5;

    assert(reaper_memory_type_size(REAPER_MEMORY_TYPE_F64) == sizeof(double));
    assert(reaper_memory_view_init(
        &view, values, 3u, REAPER_MEMORY_TYPE_F64, 2u * sizeof(double),
        5u * sizeof(double), 0u
    ) == REAPER_MEMORY_OK);
    assert(reaper_memory_view_write(&view, 1u, &replacement, sizeof(replacement)) ==
           REAPER_MEMORY_OK);
    assert(values[2] == replacement);
    assert(reaper_memory_view_read(&view, 1u, &actual, sizeof(actual)) ==
           REAPER_MEMORY_OK);
    assert(actual == replacement);
    assert(reaper_memory_view_slice(&view, 1u, 2u, &slice) == REAPER_MEMORY_OK);
    assert(reaper_memory_view_read(&slice, 1u, &actual, sizeof(actual)) ==
           REAPER_MEMORY_OK);
    assert(actual == 3.0);
    assert(reaper_memory_view_slice(&view, 3u, 1u, &slice) ==
           REAPER_MEMORY_OUT_OF_RANGE);
    assert(reaper_memory_view_read(&view, 3u, &actual, sizeof(actual)) ==
           REAPER_MEMORY_OUT_OF_RANGE);
    assert(reaper_memory_view_read(&view, 0u, &actual, sizeof(float)) ==
           REAPER_MEMORY_INVALID_ARGUMENT);

    assert(reaper_memory_view_init(
        &read_only, values, 3u, REAPER_MEMORY_TYPE_F64,
        2u * sizeof(double), 5u * sizeof(double),
        (uint32_t)REAPER_MEMORY_VIEW_READ_ONLY
    ) == REAPER_MEMORY_OK);
    assert(reaper_memory_view_write(
        &read_only, 0u, &replacement, sizeof(replacement)
    ) == REAPER_MEMORY_READ_ONLY);
}

static void test_invalid_view_ranges(void)
{
    ReaperMemoryView view;
    unsigned char bytes[16] = {0};

    assert(reaper_memory_view_init(
        &view, bytes, 3u, REAPER_MEMORY_TYPE_U64, 8u, 16u, 0u
    ) == REAPER_MEMORY_OUT_OF_RANGE);
    assert(reaper_memory_view_init(
        &view, bytes, SIZE_MAX, REAPER_MEMORY_TYPE_U64, 16u, SIZE_MAX, 0u
    ) == REAPER_MEMORY_OVERFLOW);
    assert(reaper_memory_view_init(
        &view, bytes, 1u, REAPER_MEMORY_TYPE_INVALID, 1u, 1u, 0u
    ) == REAPER_MEMORY_INVALID_ARGUMENT);
    assert(reaper_memory_view_init(
        &view, bytes, 1u, REAPER_MEMORY_TYPE_U8, 1u, 1u,
        UINT32_C(0x80000000)
    ) == REAPER_MEMORY_INVALID_ARGUMENT);
    assert(reaper_memory_view_init(
        &view, NULL, 1u, REAPER_MEMORY_TYPE_U8, 1u, 1u, 0u
    ) == REAPER_MEMORY_INVALID_ARGUMENT);
    assert(reaper_memory_view_init(
        &view, NULL, 0u, REAPER_MEMORY_TYPE_U8, 1u, 0u, 0u
    ) == REAPER_MEMORY_OK);
    assert(reaper_memory_view_init(
        &view, (void *)(uintptr_t)(UINTPTR_MAX - (uintptr_t)2u),
        1u, REAPER_MEMORY_TYPE_U8, 1u, 8u, 0u
    ) == REAPER_MEMORY_OVERFLOW);
}

static void test_overlapping_view_copies(void)
{
    unsigned char bytes[16];
    ReaperMemoryView view;

    for (size_t index = 0u; index < sizeof(bytes); ++index) {
        bytes[index] = (unsigned char)index;
    }
    assert(reaper_memory_view_init(
        &view, bytes, 2u, REAPER_MEMORY_TYPE_U64, 8u, sizeof(bytes), 0u
    ) == REAPER_MEMORY_OK);
    assert(reaper_memory_view_read(&view, 0u, bytes + 1u, 8u) ==
           REAPER_MEMORY_OK);
    assert(bytes[1] == 0u && bytes[2] == 1u && bytes[8] == 7u);
    assert(reaper_memory_view_write(&view, 1u, bytes + 1u, 8u) ==
           REAPER_MEMORY_OK);
    assert(bytes[8] == 0u && bytes[15] == 7u);
}

int main(void)
{
    assert(strcmp(reaper_memory_status_string(REAPER_MEMORY_OK), "success") == 0);
    assert(strcmp(reaper_memory_status_string(REAPER_MEMORY_CAPACITY_EXCEEDED),
                  "arena capacity exceeded") == 0);
    assert(reaper_memory_type_size(REAPER_MEMORY_TYPE_INVALID) == 0u);

    test_arena_bounds_and_alignment();
    test_marks_rewind_and_stale_epochs();
    test_secure_wipe();
    test_allocator_failure_and_ownership();
    test_typed_strided_views();
    test_invalid_view_ranges();
    test_overlapping_view_copies();
    puts("Reaper memory kernel tests passed");
    return 0;
}
