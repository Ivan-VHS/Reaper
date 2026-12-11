#include "reaper/zdmo.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

static int medal_rank_valid(ReaperZdmoMedalRank rank)
{
    return rank >= REAPER_ZDMO_MEDAL_BRONZE &&
           rank <= REAPER_ZDMO_MEDAL_DIAMOND;
}

ReaperZdmoStatus reaper_zdmo_zero_balance_i64(
    int64_t left, int64_t right, int64_t *result
)
{
    if (result == NULL) {
        return REAPER_ZDMO_INVALID_ARGUMENT;
    }
    if (left != right) {
        return REAPER_ZDMO_UNBALANCED;
    }
    *result = INT64_C(0);
    return REAPER_ZDMO_OK;
}

ReaperZdmoStatus reaper_zdmo_double_dash_i64(
    int64_t left, int64_t right, int64_t *result
)
{
    int64_t paired;

    if (result == NULL) {
        return REAPER_ZDMO_INVALID_ARGUMENT;
    }
    if (right > INT64_MAX / INT64_C(2) ||
        right < INT64_MIN / INT64_C(2)) {
        return REAPER_ZDMO_OVERFLOW;
    }

    paired = right * INT64_C(2);
    if ((paired < 0 && left > INT64_MAX + paired) ||
        (paired > 0 && left < INT64_MIN + paired)) {
        return REAPER_ZDMO_OVERFLOW;
    }

    *result = left - paired;
    return REAPER_ZDMO_OK;
}

ReaperZdmoStatus reaper_zdmo_medal_assign_i64(
    int64_t value,
    ReaperZdmoMedalRank rank,
    const char *medal_id,
    const char *reason,
    uint64_t issued_at,
    ReaperZdmoMedaledI64 *out
)
{
    size_t id_length;
    size_t reason_length;

    if (medal_id == NULL || reason == NULL || out == NULL ||
        !medal_rank_valid(rank)) {
        return REAPER_ZDMO_INVALID_ARGUMENT;
    }

    id_length = strlen(medal_id);
    reason_length = strlen(reason);
    if (id_length == 0u || id_length > REAPER_ZDMO_MAX_MEDAL_ID_BYTES ||
        reason_length == 0u || reason_length > REAPER_ZDMO_MAX_MEDAL_REASON_BYTES) {
        return REAPER_ZDMO_INVALID_ARGUMENT;
    }

    memset(out, 0, sizeof *out);
    out->value = value;
    out->issued_at = issued_at;
    out->rank = rank;
    memcpy(out->medal_id, medal_id, id_length + 1u);
    memcpy(out->reason, reason, reason_length + 1u);
    return REAPER_ZDMO_OK;
}

void reaper_zdmo_obscura_init(
    ReaperZdmoObscuraPool *pool,
    size_t max_bytes,
    size_t max_entries
)
{
    if (pool == NULL) {
        return;
    }

    memset(pool, 0, sizeof *pool);
    if (max_bytes > REAPER_ZDMO_MAX_POOL_BYTES) {
        max_bytes = REAPER_ZDMO_MAX_POOL_BYTES;
    }
    if (max_entries > REAPER_ZDMO_MAX_POOL_ENTRIES) {
        max_entries = REAPER_ZDMO_MAX_POOL_ENTRIES;
    }
    pool->max_bytes = max_bytes;
    pool->max_entries = max_entries;
    pool->next_allocation_id = UINT32_C(1);
}

static ReaperZdmoReservation *free_slot(ReaperZdmoObscuraPool *pool)
{
    for (size_t index = 0u; index < pool->max_entries; ++index) {
        if (!pool->entries[index].active) {
            return &pool->entries[index];
        }
    }
    return NULL;
}

static int allocation_id_is_active(
    const ReaperZdmoObscuraPool *pool,
    uint32_t allocation_id
)
{
    for (size_t index = 0u; index < pool->max_entries; ++index) {
        if (pool->entries[index].active &&
            pool->entries[index].allocation_id == allocation_id) {
            return 1;
        }
    }
    return 0;
}

static uint32_t next_free_allocation_id(ReaperZdmoObscuraPool *pool)
{
    uint32_t candidate = pool->next_allocation_id;
    for (size_t attempt = 0u; attempt <= pool->max_entries; ++attempt) {
        if (candidate == 0u) {
            candidate = UINT32_C(1);
        }
        if (!allocation_id_is_active(pool, candidate)) {
            pool->next_allocation_id = candidate + UINT32_C(1);
            if (pool->next_allocation_id == 0u) {
                pool->next_allocation_id = UINT32_C(1);
            }
            return candidate;
        }
        ++candidate;
    }
    return 0u;
}

ReaperZdmoStatus reaper_zdmo_obscura_reserve(
    ReaperZdmoObscuraPool *pool,
    size_t byte_count,
    uint64_t now,
    uint64_t ttl_ticks,
    const char *tag,
    uint32_t *allocation_id
)
{
    ReaperZdmoReservation *slot;
    unsigned char *storage;
    uint32_t id;
    size_t tag_length;

    if (pool == NULL || tag == NULL || allocation_id == NULL ||
        byte_count == 0u || byte_count > 64u || ttl_ticks == 0u ||
        pool->max_bytes > REAPER_ZDMO_MAX_POOL_BYTES ||
        pool->max_entries > REAPER_ZDMO_MAX_POOL_ENTRIES ||
        pool->active_entries > pool->max_entries ||
        pool->used_bytes > pool->max_bytes) {
        return REAPER_ZDMO_INVALID_ARGUMENT;
    }

    tag_length = strlen(tag);
    if (tag_length == 0u || tag_length > REAPER_ZDMO_MAX_TAG_BYTES ||
        now > UINT64_MAX - ttl_ticks) {
        return REAPER_ZDMO_INVALID_ARGUMENT;
    }

    if (pool->active_entries >= pool->max_entries ||
        byte_count > pool->max_bytes ||
        pool->used_bytes > pool->max_bytes - byte_count) {
        return REAPER_ZDMO_BUDGET_EXCEEDED;
    }

    slot = free_slot(pool);
    if (slot == NULL) {
        return REAPER_ZDMO_BUDGET_EXCEEDED;
    }

    id = next_free_allocation_id(pool);
    if (id == 0u) {
        return REAPER_ZDMO_BUDGET_EXCEEDED;
    }

    storage = calloc(byte_count, sizeof *storage);
    if (storage == NULL) {
        return REAPER_ZDMO_BUDGET_EXCEEDED;
    }

    memset(slot, 0, sizeof *slot);
    slot->allocation_id = id;
    slot->storage = storage;
    slot->byte_count = byte_count;
    slot->expires_at = now + ttl_ticks;
    memcpy(slot->tag, tag, tag_length + 1u);
    slot->active = 1;

    pool->used_bytes += byte_count;
    ++pool->active_entries;
    *allocation_id = id;
    return REAPER_ZDMO_OK;
}

ReaperZdmoStatus reaper_zdmo_obscura_release(
    ReaperZdmoObscuraPool *pool,
    uint32_t allocation_id
)
{
    if (pool == NULL || allocation_id == 0u ||
        pool->max_entries > REAPER_ZDMO_MAX_POOL_ENTRIES) {
        return REAPER_ZDMO_INVALID_ARGUMENT;
    }

    for (size_t index = 0u; index < pool->max_entries; ++index) {
        ReaperZdmoReservation *entry = &pool->entries[index];
        if (entry->active && entry->allocation_id == allocation_id) {
            free(entry->storage);
            pool->used_bytes -= entry->byte_count;
            --pool->active_entries;
            memset(entry, 0, sizeof *entry);
            return REAPER_ZDMO_OK;
        }
    }
    return REAPER_ZDMO_NOT_FOUND;
}

size_t reaper_zdmo_obscura_expire(
    ReaperZdmoObscuraPool *pool,
    uint64_t now
)
{
    size_t released = 0u;

    if (pool == NULL || pool->max_entries > REAPER_ZDMO_MAX_POOL_ENTRIES) {
        return 0u;
    }

    for (size_t index = 0u; index < pool->max_entries; ++index) {
        ReaperZdmoReservation *entry = &pool->entries[index];
        if (entry->active && entry->expires_at <= now) {
            free(entry->storage);
            pool->used_bytes -= entry->byte_count;
            --pool->active_entries;
            memset(entry, 0, sizeof *entry);
            ++released;
        }
    }
    return released;
}

void reaper_zdmo_obscura_destroy(ReaperZdmoObscuraPool *pool)
{
    if (pool == NULL) {
        return;
    }

    for (size_t index = 0u; index < REAPER_ZDMO_MAX_POOL_ENTRIES; ++index) {
        if (pool->entries[index].active) {
            free(pool->entries[index].storage);
        }
    }
    memset(pool, 0, sizeof *pool);
}
