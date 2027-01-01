#ifndef REAPER_MARTIAL_H
#define REAPER_MARTIAL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_MARTIAL_ABI_V1 UINT32_C(1)
#define REAPER_MARTIAL_SCORE_MAX UINT8_C(100)

typedef enum {
    REAPER_MARTIAL_GUARDIAN = 0,
    REAPER_MARTIAL_WATCHMAN,
    REAPER_MARTIAL_LOOKOUT,
    REAPER_MARTIAL_SENTRY,
    REAPER_MARTIAL_GUARD,
    REAPER_MARTIAL_PROTECTOR,
    REAPER_MARTIAL_SHOU,
    REAPER_MARTIAL_WARDEN,
    REAPER_MARTIAL_CUSTODIAN,
    REAPER_MARTIAL_DEFENDER,
    REAPER_MARTIAL_OVERSEER,
    REAPER_MARTIAL_VIGIL,
    REAPER_MARTIAL_WATCHER,
    REAPER_MARTIAL_PATROL,
    REAPER_MARTIAL_GATEKEEPER,
    REAPER_MARTIAL_SHOUWANGZHE,
    REAPER_MARTIAL_SAFEGUARD,
    REAPER_MARTIAL_MONITOR,
    REAPER_MARTIAL_OBSERVER,
    REAPER_MARTIAL_SHOUWEI,
    REAPER_MARTIAL_PROFILE_COUNT
} ReaperMartialProfile;

typedef enum {
    REAPER_MARTIAL_OK = 0,
    REAPER_MARTIAL_INVALID_ARGUMENT = 1,
    REAPER_MARTIAL_METRIC_OUT_OF_RANGE = 2
} ReaperMartialStatus;

typedef struct {
    uint8_t stance;
    uint8_t balance;
    uint8_t timing;
    uint8_t control;
    uint8_t awareness;
    uint8_t mobility;
    uint8_t weapon_skill;
    uint8_t discipline;
} ReaperMartialMetrics;

/*
 * Calculate one deterministic 0..100 training-fit score.
 * The output is left unchanged when validation fails.
 */
ReaperMartialStatus reaper_martial_score(
    ReaperMartialProfile profile,
    const ReaperMartialMetrics *metrics,
    uint8_t *score
);

/* Return the canonical lowercase profile identifier, or NULL when invalid. */
const char *reaper_martial_profile_name(
    ReaperMartialProfile profile
);

#ifdef __cplusplus
}
#endif

#endif
