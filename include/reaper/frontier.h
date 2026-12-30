#ifndef REAPER_FRONTIER_H
#define REAPER_FRONTIER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_FRONTIER_VERSION 1u
#define REAPER_FRONTIER_RESOURCE_COUNT 7u
#define REAPER_FRONTIER_METER_COUNT 5u
#define REAPER_FRONTIER_METER_MAX 1000u
#define REAPER_FRONTIER_MAX_STEP_TICKS 10000u
#define REAPER_FRONTIER_MAX_DIE_FACES 100u
#define REAPER_FRONTIER_RANDOM_RETRY_LIMIT 16u

typedef enum {
    REAPER_FRONTIER_OK = 0,
    REAPER_FRONTIER_INVALID_ARGUMENT = 1,
    REAPER_FRONTIER_OUT_OF_RANGE = 2,
    REAPER_FRONTIER_INSUFFICIENT_RESOURCE = 3,
    REAPER_FRONTIER_OVERFLOW = 4,
    REAPER_FRONTIER_RETRY_LIMIT = 5
} ReaperFrontierStatus;

typedef enum {
    REAPER_FRONTIER_WATER = 0,
    REAPER_FRONTIER_FOOD,
    REAPER_FRONTIER_FUEL,
    REAPER_FRONTIER_MATERIAL,
    REAPER_FRONTIER_MEDICINE,
    REAPER_FRONTIER_TROPHY,
    REAPER_FRONTIER_CURRENCY
} ReaperFrontierResource;

typedef struct {
    uint64_t available[REAPER_FRONTIER_RESOURCE_COUNT];
    uint64_t reserved[REAPER_FRONTIER_RESOURCE_COUNT];
    uint64_t consumed[REAPER_FRONTIER_RESOURCE_COUNT];
    uint64_t generation;
} ReaperFrontierLedger;

ReaperFrontierStatus reaper_frontier_ledger_init(ReaperFrontierLedger *ledger);
int reaper_frontier_ledger_valid(const ReaperFrontierLedger *ledger);
ReaperFrontierStatus reaper_frontier_ledger_credit(
    ReaperFrontierLedger *ledger,
    ReaperFrontierResource resource,
    uint64_t amount
);
ReaperFrontierStatus reaper_frontier_ledger_reserve(
    ReaperFrontierLedger *ledger,
    ReaperFrontierResource resource,
    uint64_t amount
);
ReaperFrontierStatus reaper_frontier_ledger_commit(
    ReaperFrontierLedger *ledger,
    ReaperFrontierResource resource,
    uint64_t amount
);
ReaperFrontierStatus reaper_frontier_ledger_release(
    ReaperFrontierLedger *ledger,
    ReaperFrontierResource resource,
    uint64_t amount
);

typedef struct {
    uint64_t state;
    uint64_t draws;
} ReaperFrontierRng;

ReaperFrontierStatus reaper_frontier_rng_seed(
    ReaperFrontierRng *rng,
    uint64_t seed
);
ReaperFrontierStatus reaper_frontier_rng_bounded(
    ReaperFrontierRng *rng,
    uint32_t exclusive_bound,
    uint32_t *value
);
ReaperFrontierStatus reaper_frontier_rng_roll(
    ReaperFrontierRng *rng,
    uint32_t faces,
    uint32_t *value
);

typedef struct {
    uint16_t meters[REAPER_FRONTIER_METER_COUNT];
    uint64_t tick;
} ReaperFrontierMeters;

typedef struct {
    uint16_t drain_per_tick[REAPER_FRONTIER_METER_COUNT];
    uint16_t recovery_per_tick[REAPER_FRONTIER_METER_COUNT];
} ReaperFrontierForcing;

int reaper_frontier_meters_valid(const ReaperFrontierMeters *meters);
int reaper_frontier_forcing_valid(const ReaperFrontierForcing *forcing);
ReaperFrontierStatus reaper_frontier_advance(
    const ReaperFrontierMeters *before,
    const ReaperFrontierForcing *forcing,
    uint32_t elapsed_ticks,
    ReaperFrontierMeters *after
);

typedef struct {
    uint16_t light_permille;
    uint16_t clarity_permille;
    uint16_t distance_permille;
    uint16_t motion_permille;
    uint16_t occlusion_permille;
} ReaperFrontierPerception;

ReaperFrontierStatus reaper_frontier_perception_score(
    const ReaperFrontierPerception *perception,
    uint16_t *score_permille
);

typedef enum {
    REAPER_FRONTIER_ARCHETYPE_SCOUT = 0,
    REAPER_FRONTIER_ARCHETYPE_RANGER,
    REAPER_FRONTIER_ARCHETYPE_SURVIVOR,
    REAPER_FRONTIER_ARCHETYPE_GUARDIAN,
    REAPER_FRONTIER_ARCHETYPE_TRICKSTER,
    REAPER_FRONTIER_ARCHETYPE_LEADER,
    REAPER_FRONTIER_ARCHETYPE_MYSTIC,
    REAPER_FRONTIER_ARCHETYPE_GAMBLER,
    REAPER_FRONTIER_ARCHETYPE_CRAFTSMAN,
    REAPER_FRONTIER_ARCHETYPE_SCHOLAR,
    REAPER_FRONTIER_ARCHETYPE_BROKER,
    REAPER_FRONTIER_ARCHETYPE_WARDEN,
    REAPER_FRONTIER_ARCHETYPE_COUNT
} ReaperFrontierArchetype;

int reaper_frontier_archetype_valid(ReaperFrontierArchetype archetype);

#ifdef __cplusplus
}
#endif

#endif
