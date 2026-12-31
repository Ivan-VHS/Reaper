#include "reaper/memory.h"

#ifdef REAPER_USE_ZIG_NATIVE_ABI
#include "ivhs_reaper_zig.h"
#endif

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef REAPER_USE_ZIG_NATIVE_ABI
static int slice_range_valid(size_t length, size_t start, size_t count)
{
    size_t end = 0u;
    return ivhs_reaper_slice_end(length, start, count, &end) == IVHS_REAPER_ZIG_OK;
}
#else
static int slice_range_valid(size_t length, size_t start, size_t count)
{
    return start <= length && count <= length - start;
}
#endif

static int align_forward_address(uintptr_t current, size_t alignment, uintptr_t *out)
{
    if (out == NULL || alignment == 0u || (alignment & (alignment - 1u)) != 0u) {
        return 1;
    }
#ifdef REAPER_USE_ZIG_NATIVE_ABI
    size_t aligned;

    if ((uintmax_t)current > (uintmax_t)SIZE_MAX ||
        ivhs_reaper_size_align_forward((size_t)current, alignment, &aligned) != IVHS_REAPER_ZIG_OK ||
        (uintmax_t)aligned > (uintmax_t)UINTPTR_MAX) {
        return 1;
    }
    *out = (uintptr_t)aligned;
#else
    uintptr_t padding = ((uintptr_t)0u - current) & (uintptr_t)(alignment - 1u);

    if (padding > UINTPTR_MAX - current) {
        return 1;
    }
    *out = current + padding;
#endif
    return 0;
}

#define REAPER_ARENA_STATE UINT32_C(0x52504131)

static int is_power_of_two(size_t value)
{
    return value != 0u && (value & (value - 1u)) == 0u;
}

static int add_overflow_size(size_t left, size_t right, size_t *out)
{
#ifdef REAPER_USE_ZIG_NATIVE_ABI
    if (out == NULL) {
        return 1;
    }
    return ivhs_reaper_size_add(left, right, out) != IVHS_REAPER_ZIG_OK;
#else
    if (out == NULL || left > SIZE_MAX - right) {
        return 1;
    }
    *out = left + right;
    return 0;
#endif
}

static int multiply_overflow_size(size_t left, size_t right, size_t *out)
{
#ifdef REAPER_USE_ZIG_NATIVE_ABI
    if (out == NULL) {
        return 1;
    }
    return ivhs_reaper_size_multiply(left, right, out) != IVHS_REAPER_ZIG_OK;
#else
    if (out == NULL || (left != 0u && right > SIZE_MAX / left)) {
        return 1;
    }
    *out = left * right;
    return 0;
#endif
}

static int pointer_range_valid(const void *pointer, size_t extent)
{
    uintptr_t base;

    if (pointer == NULL) {
        return extent == 0u;
    }

    base = (uintptr_t)pointer;
    return (uintmax_t)extent <= (uintmax_t)(UINTPTR_MAX - base);
}

static int ranges_overlap(
    const void *left,
    size_t left_size,
    const void *right,
    size_t right_size)
{
    uintptr_t left_begin;
    uintptr_t right_begin;
    uintptr_t left_end;
    uintptr_t right_end;

    if (left_size == 0u || right_size == 0u) {
        return 0;
    }
    if (!pointer_range_valid(left, left_size) ||
        !pointer_range_valid(right, right_size)) {
        return 1;
    }

    left_begin = (uintptr_t)left;
    right_begin = (uintptr_t)right;
    left_end = left_begin + (uintptr_t)left_size;
    right_end = right_begin + (uintptr_t)right_size;
    return left_begin < right_end && right_begin < left_end;
}

static int arena_valid(const ReaperArena *arena)
{
    if (arena == NULL || arena->state != REAPER_ARENA_STATE ||
        arena->used > arena->capacity || arena->peak_used > arena->capacity ||
        arena->used > arena->peak_used || arena->epoch == 0u ||
        (arena->capacity != 0u && arena->storage == NULL) ||
        !pointer_range_valid(arena->storage, arena->capacity) ||
        arena->owns_storage > 1u) {
        return 0;
    }

    if (arena->owns_storage != 0u &&
        (arena->allocator.allocate == NULL ||
         arena->allocator.deallocate == NULL)) {
        return 0;
    }

    return 1;
}

static void wipe_bytes(void *memory, size_t length)
{
    volatile unsigned char *cursor = (volatile unsigned char *)memory;

    while (length > 0u) {
        *cursor = 0u;
        ++cursor;
        --length;
    }
}

static void advance_epoch(ReaperArena *arena)
{
    ++arena->epoch;
    if (arena->epoch == 0u) {
        arena->epoch = 1u;
    }
}

static void *default_allocate(void *user_data, size_t size)
{
    (void)user_data;
    return malloc(size);
}

static void default_deallocate(void *user_data, void *pointer)
{
    (void)user_data;
    free(pointer);
}

size_t reaper_memory_type_size(ReaperMemoryType type)
{
    switch (type) {
    case REAPER_MEMORY_TYPE_U8:
    case REAPER_MEMORY_TYPE_I8:
    case REAPER_MEMORY_TYPE_BYTES:
        return 1u;
    case REAPER_MEMORY_TYPE_U16:
    case REAPER_MEMORY_TYPE_I16:
        return 2u;
    case REAPER_MEMORY_TYPE_U32:
    case REAPER_MEMORY_TYPE_I32:
    case REAPER_MEMORY_TYPE_F32:
        return 4u;
    case REAPER_MEMORY_TYPE_U64:
    case REAPER_MEMORY_TYPE_I64:
    case REAPER_MEMORY_TYPE_F64:
        return 8u;
    case REAPER_MEMORY_TYPE_INVALID:
    default:
        return 0u;
    }
}

const char *reaper_memory_status_string(ReaperMemoryStatus status)
{
    switch (status) {
    case REAPER_MEMORY_OK:
        return "success";
    case REAPER_MEMORY_INVALID_ARGUMENT:
        return "invalid argument";
    case REAPER_MEMORY_INVALID_STATE:
        return "invalid arena state";
    case REAPER_MEMORY_OUT_OF_RANGE:
        return "range is outside the available storage";
    case REAPER_MEMORY_OVERFLOW:
        return "size or address arithmetic overflow";
    case REAPER_MEMORY_CAPACITY_EXCEEDED:
        return "arena capacity exceeded";
    case REAPER_MEMORY_OUT_OF_MEMORY:
        return "backing allocator failed";
    case REAPER_MEMORY_STALE_MARK:
        return "arena mark is stale or belongs to another arena";
    case REAPER_MEMORY_READ_ONLY:
        return "view is read-only";
    default:
        return "unknown memory status";
    }
}

ReaperMemoryStatus reaper_memory_view_init(
    ReaperMemoryView *out,
    void *data,
    size_t count,
    ReaperMemoryType type,
    size_t stride_bytes,
    size_t extent_bytes,
    uint32_t flags)
{
    ReaperMemoryView candidate;
    size_t element_size;
    size_t last_offset;
    size_t required;

    if (out == NULL) {
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }

    element_size = reaper_memory_type_size(type);
    if (element_size == 0u || stride_bytes < element_size ||
        (flags & ~((uint32_t)REAPER_MEMORY_VIEW_READ_ONLY)) != 0u) {
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }

    if (count == 0u) {
        if (data != NULL || extent_bytes != 0u) {
            return REAPER_MEMORY_INVALID_ARGUMENT;
        }
    } else {
        if (data == NULL) {
            return REAPER_MEMORY_INVALID_ARGUMENT;
        }
        if (multiply_overflow_size(count - 1u, stride_bytes, &last_offset) ||
            add_overflow_size(last_offset, element_size, &required)) {
            return REAPER_MEMORY_OVERFLOW;
        }
        if (required > extent_bytes) {
            return REAPER_MEMORY_OUT_OF_RANGE;
        }
        if (!pointer_range_valid(data, extent_bytes)) {
            return REAPER_MEMORY_OVERFLOW;
        }
    }

    candidate.data = data;
    candidate.count = count;
    candidate.element_size = element_size;
    candidate.stride_bytes = stride_bytes;
    candidate.extent_bytes = extent_bytes;
    candidate.type = type;
    candidate.flags = flags;
    *out = candidate;
    return REAPER_MEMORY_OK;
}

ReaperMemoryStatus reaper_memory_view_validate(const ReaperMemoryView *view)
{
    ReaperMemoryView checked;

    if (view == NULL) {
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }

    return reaper_memory_view_init(
        &checked, view->data, view->count, view->type,
        view->stride_bytes, view->extent_bytes, view->flags
    );
}

ReaperMemoryStatus reaper_memory_view_slice(
    const ReaperMemoryView *source,
    size_t first,
    size_t count,
    ReaperMemoryView *out)
{
    ReaperMemoryStatus status;
    size_t offset;

    status = reaper_memory_view_validate(source);
    if (status != REAPER_MEMORY_OK) {
        return status;
    }
    if (out == NULL) {
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }
    if (!slice_range_valid(source->count, first, count)) {
        return REAPER_MEMORY_OUT_OF_RANGE;
    }

    if (count == 0u) {
        return reaper_memory_view_init(
            out, NULL, 0u, source->type, source->stride_bytes, 0u,
            source->flags & (uint32_t)REAPER_MEMORY_VIEW_READ_ONLY
        );
    }

    if (multiply_overflow_size(first, source->stride_bytes, &offset)) {
        return REAPER_MEMORY_OVERFLOW;
    }
    if (offset > source->extent_bytes) {
        return REAPER_MEMORY_OUT_OF_RANGE;
    }

    return reaper_memory_view_init(
        out, (unsigned char *)source->data + offset, count, source->type,
        source->stride_bytes, source->extent_bytes - offset,
        source->flags & (uint32_t)REAPER_MEMORY_VIEW_READ_ONLY
    );
}

ReaperMemoryStatus reaper_memory_view_read(
    const ReaperMemoryView *view,
    size_t index,
    void *out,
    size_t out_size)
{
    ReaperMemoryStatus status;
    size_t offset;

    status = reaper_memory_view_validate(view);
    if (status != REAPER_MEMORY_OK) {
        return status;
    }
    if (out == NULL || out_size != view->element_size) {
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }
    if (!slice_range_valid(view->count, index, 1u)) {
        return REAPER_MEMORY_OUT_OF_RANGE;
    }
    if (multiply_overflow_size(index, view->stride_bytes, &offset)) {
        return REAPER_MEMORY_OVERFLOW;
    }

    memmove(out, (const unsigned char *)view->data + offset, view->element_size);
    return REAPER_MEMORY_OK;
}

ReaperMemoryStatus reaper_memory_view_write(
    ReaperMemoryView *view,
    size_t index,
    const void *value,
    size_t value_size)
{
    ReaperMemoryStatus status;
    size_t offset;

    status = reaper_memory_view_validate(view);
    if (status != REAPER_MEMORY_OK) {
        return status;
    }
    if (value == NULL || value_size != view->element_size) {
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }
    if ((view->flags & (uint32_t)REAPER_MEMORY_VIEW_READ_ONLY) != 0u) {
        return REAPER_MEMORY_READ_ONLY;
    }
    if (!slice_range_valid(view->count, index, 1u)) {
        return REAPER_MEMORY_OUT_OF_RANGE;
    }
    if (multiply_overflow_size(index, view->stride_bytes, &offset)) {
        return REAPER_MEMORY_OVERFLOW;
    }

    memmove((unsigned char *)view->data + offset, value, view->element_size);
    return REAPER_MEMORY_OK;
}

ReaperMemoryStatus reaper_arena_init(
    ReaperArena *arena,
    void *storage,
    size_t capacity)
{
    if (arena == NULL || (capacity != 0u && storage == NULL)) {
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }
    if (!pointer_range_valid(storage, capacity)) {
        return REAPER_MEMORY_OVERFLOW;
    }
    if (ranges_overlap(arena, sizeof(*arena), storage, capacity)) {
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }

    memset(arena, 0, sizeof(*arena));
    arena->storage = (unsigned char *)storage;
    arena->capacity = capacity;
    arena->epoch = UINT64_C(1);
    arena->state = REAPER_ARENA_STATE;
    return REAPER_MEMORY_OK;
}

ReaperMemoryStatus reaper_arena_create(
    ReaperArena *arena,
    size_t capacity,
    const ReaperMemoryAllocator *allocator)
{
    ReaperMemoryAllocator chosen;
    void *storage;

    if (arena == NULL || capacity == 0u) {
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }

    if (allocator == NULL) {
        chosen.user_data = NULL;
        chosen.allocate = default_allocate;
        chosen.deallocate = default_deallocate;
    } else {
        if (allocator->allocate == NULL || allocator->deallocate == NULL) {
            return REAPER_MEMORY_INVALID_ARGUMENT;
        }
        chosen = *allocator;
    }

    storage = chosen.allocate(chosen.user_data, capacity);
    if (storage == NULL) {
        return REAPER_MEMORY_OUT_OF_MEMORY;
    }
    if (!pointer_range_valid(storage, capacity)) {
        chosen.deallocate(chosen.user_data, storage);
        return REAPER_MEMORY_OVERFLOW;
    }
    if (ranges_overlap(arena, sizeof(*arena), storage, capacity)) {
        chosen.deallocate(chosen.user_data, storage);
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }

    memset(arena, 0, sizeof(*arena));
    arena->storage = (unsigned char *)storage;
    arena->capacity = capacity;
    arena->allocator = chosen;
    arena->epoch = UINT64_C(1);
    arena->owns_storage = 1u;
    arena->state = REAPER_ARENA_STATE;
    return REAPER_MEMORY_OK;
}

ReaperMemoryStatus reaper_arena_alloc(
    ReaperArena *arena,
    size_t size,
    size_t alignment,
    void **out)
{
    uintptr_t base;
    uintptr_t current;
    uintptr_t aligned_address;
    uintptr_t padding_value;
    size_t padding;
    size_t remaining;
    size_t aligned_offset;
    size_t end;

    if (out == NULL) {
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }
    *out = NULL;

    if (!arena_valid(arena)) {
        return REAPER_MEMORY_INVALID_STATE;
    }
    if (size == 0u || !is_power_of_two(alignment)) {
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }
    if (arena->allocation_count == SIZE_MAX) {
        return REAPER_MEMORY_OVERFLOW;
    }
    if (arena->storage == NULL) {
        return REAPER_MEMORY_CAPACITY_EXCEEDED;
    }

    base = (uintptr_t)arena->storage;
    if ((uintmax_t)arena->used > (uintmax_t)(UINTPTR_MAX - base) ||
        (uintmax_t)(alignment - 1u) > (uintmax_t)UINTPTR_MAX) {
        return REAPER_MEMORY_OVERFLOW;
    }

    current = base + (uintptr_t)arena->used;
    if (align_forward_address(current, alignment, &aligned_address) != 0 ||
        aligned_address < current) {
        return REAPER_MEMORY_OVERFLOW;
    }
    padding_value = aligned_address - current;
    if ((uintmax_t)padding_value > (uintmax_t)SIZE_MAX) {
        return REAPER_MEMORY_OVERFLOW;
    }
    padding = (size_t)padding_value;
    remaining = arena->capacity - arena->used;

    if (padding > remaining || size > remaining - padding) {
        return REAPER_MEMORY_CAPACITY_EXCEEDED;
    }
    if (add_overflow_size(arena->used, padding, &aligned_offset) ||
        add_overflow_size(aligned_offset, size, &end)) {
        return REAPER_MEMORY_OVERFLOW;
    }
    if (end > arena->capacity) {
        return REAPER_MEMORY_CAPACITY_EXCEEDED;
    }

    arena->used = end;
    if (end > arena->peak_used) {
        arena->peak_used = end;
    }
    ++arena->allocation_count;
    *out = arena->storage + aligned_offset;
    return REAPER_MEMORY_OK;
}

ReaperMemoryStatus reaper_arena_mark(
    const ReaperArena *arena,
    ReaperArenaMark *out)
{
    if (out == NULL) {
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }
    if (!arena_valid(arena)) {
        return REAPER_MEMORY_INVALID_STATE;
    }

    out->owner = arena;
    out->used = arena->used;
    out->allocation_count = arena->allocation_count;
    out->epoch = arena->epoch;
    return REAPER_MEMORY_OK;
}

ReaperMemoryStatus reaper_arena_rewind(
    ReaperArena *arena,
    ReaperArenaMark mark,
    int clear_released)
{
    if (!arena_valid(arena)) {
        return REAPER_MEMORY_INVALID_STATE;
    }
    if (clear_released != 0 && clear_released != 1) {
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }
    if (mark.owner != arena || mark.epoch != arena->epoch) {
        return REAPER_MEMORY_STALE_MARK;
    }
    if (mark.used > arena->used ||
        mark.allocation_count > arena->allocation_count) {
        return REAPER_MEMORY_OUT_OF_RANGE;
    }

    if (clear_released != 0 && mark.used < arena->used) {
        memset(arena->storage + mark.used, 0, arena->used - mark.used);
    }
    arena->used = mark.used;
    arena->allocation_count = mark.allocation_count;
    return REAPER_MEMORY_OK;
}

ReaperMemoryStatus reaper_arena_get_stats(
    const ReaperArena *arena,
    ReaperArenaStats *out)
{
    if (out == NULL) {
        return REAPER_MEMORY_INVALID_ARGUMENT;
    }
    if (!arena_valid(arena)) {
        return REAPER_MEMORY_INVALID_STATE;
    }

    out->capacity = arena->capacity;
    out->used = arena->used;
    out->available = arena->capacity - arena->used;
    out->peak_used = arena->peak_used;
    out->allocation_count = arena->allocation_count;
    return REAPER_MEMORY_OK;
}

ReaperMemoryStatus reaper_arena_reset(ReaperArena *arena)
{
    if (!arena_valid(arena)) {
        return REAPER_MEMORY_INVALID_STATE;
    }

    arena->used = 0u;
    arena->allocation_count = 0u;
    advance_epoch(arena);
    return REAPER_MEMORY_OK;
}

ReaperMemoryStatus reaper_arena_reset_secure(ReaperArena *arena)
{
    if (!arena_valid(arena)) {
        return REAPER_MEMORY_INVALID_STATE;
    }

    if (arena->peak_used > 0u) {
        wipe_bytes(arena->storage, arena->peak_used);
    }
    arena->used = 0u;
    arena->peak_used = 0u;
    arena->allocation_count = 0u;
    advance_epoch(arena);
    return REAPER_MEMORY_OK;
}

static ReaperMemoryStatus arena_destroy(ReaperArena *arena, int secure)
{
    if (!arena_valid(arena)) {
        return REAPER_MEMORY_INVALID_STATE;
    }

    if (secure != 0 && arena->peak_used > 0u) {
        wipe_bytes(arena->storage, arena->peak_used);
    }
    if (arena->owns_storage != 0u) {
        arena->allocator.deallocate(arena->allocator.user_data, arena->storage);
    }
    memset(arena, 0, sizeof(*arena));
    return REAPER_MEMORY_OK;
}

ReaperMemoryStatus reaper_arena_destroy(ReaperArena *arena)
{
    return arena_destroy(arena, 0);
}

ReaperMemoryStatus reaper_arena_destroy_secure(ReaperArena *arena)
{
    return arena_destroy(arena, 1);
}
