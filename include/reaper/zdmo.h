#ifndef REAPER_ZDMO_H
#define REAPER_ZDMO_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_ZDMO_MAX_POOL_BYTES 4096u
#define REAPER_ZDMO_MAX_POOL_ENTRIES 128u
#define REAPER_ZDMO_MAX_TAG_BYTES 128u
#define REAPER_ZDMO_MAX_MEDAL_ID_BYTES 128u
#define REAPER_ZDMO_MAX_MEDAL_REASON_BYTES 256u

typedef enum {
    REAPER_ZDMO_OK = 0,
    REAPER_ZDMO_INVALID_ARGUMENT,
    REAPER_ZDMO_UNBALANCED,
    REAPER_ZDMO_OVERFLOW,
    REAPER_ZDMO_BUDGET_EXCEEDED,
    REAPER_ZDMO_NOT_FOUND
} ReaperZdmoStatus;

typedef enum {
    REAPER_ZDMO_MEDAL_BRONZE = 1,
    REAPER_ZDMO_MEDAL_SILVER,
    REAPER_ZDMO_MEDAL_GOLD,
    REAPER_ZDMO_MEDAL_OBSCURA,
    REAPER_ZDMO_MEDAL_DIAMOND
} ReaperZdmoMedalRank;

typedef struct {
    int64_t value;
    uint64_t issued_at;
    ReaperZdmoMedalRank rank;
    char medal_id[REAPER_ZDMO_MAX_MEDAL_ID_BYTES + 1u];
    char reason[REAPER_ZDMO_MAX_MEDAL_REASON_BYTES + 1u];
} ReaperZdmoMedaledI64;

typedef struct {
    uint32_t allocation_id;
    unsigned char *storage;
    size_t byte_count;
    uint64_t expires_at;
    char tag[REAPER_ZDMO_MAX_TAG_BYTES + 1u];
    int active;
} ReaperZdmoReservation;

typedef struct {
    size_t max_bytes;
    size_t used_bytes;
    size_t max_entries;
    size_t active_entries;
    uint32_t next_allocation_id;
    ReaperZdmoReservation entries[REAPER_ZDMO_MAX_POOL_ENTRIES];
} ReaperZdmoObscuraPool;

/* +-: prove exact equality and produce the additive identity. */
ReaperZdmoStatus reaper_zdmo_zero_balance_i64(
    int64_t left, int64_t right, int64_t *result
);

/* --: paired debit, defined as left - (2 * right), with checked overflow. */
ReaperZdmoStatus reaper_zdmo_double_dash_i64(
    int64_t left, int64_t right, int64_t *result
);

/* =+: create an immutable scalar medal record; strings are copied into output. */
ReaperZdmoStatus reaper_zdmo_medal_assign_i64(
    int64_t value,
    ReaperZdmoMedalRank rank,
    const char *medal_id,
    const char *reason,
    uint64_t issued_at,
    ReaperZdmoMedaledI64 *out
);

void reaper_zdmo_obscura_init(
    ReaperZdmoObscuraPool *pool,
    size_t max_bytes,
    size_t max_entries
);

/* =$=: reserve a bounded, zero-filled scratch allocation with a finite lifetime. */
ReaperZdmoStatus reaper_zdmo_obscura_reserve(
    ReaperZdmoObscuraPool *pool,
    size_t byte_count,
    uint64_t now,
    uint64_t ttl_ticks,
    const char *tag,
    uint32_t *allocation_id
);

ReaperZdmoStatus reaper_zdmo_obscura_release(
    ReaperZdmoObscuraPool *pool,
    uint32_t allocation_id
);

size_t reaper_zdmo_obscura_expire(
    ReaperZdmoObscuraPool *pool,
    uint64_t now
);

void reaper_zdmo_obscura_destroy(ReaperZdmoObscuraPool *pool);

#ifdef __cplusplus
}
#endif

#endif
