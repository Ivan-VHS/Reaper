#ifndef REAPER_MARTIAL_GUARDIAN_H
#define REAPER_MARTIAL_GUARDIAN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_MARTIAL_GUARDIAN_ABI_V1 UINT32_C(1)
#define REAPER_MARTIAL_GUARDIAN_SCORE_MAX UINT8_C(100)

typedef enum {
    REAPER_MARTIAL_GUARDIAN_GUARDIAN = 0,
    REAPER_MARTIAL_GUARDIAN_WATCHMAN,
    REAPER_MARTIAL_GUARDIAN_LOOKOUT,
    REAPER_MARTIAL_GUARDIAN_SENTRY,
    REAPER_MARTIAL_GUARDIAN_GUARD,
    REAPER_MARTIAL_GUARDIAN_PROTECTOR,
    REAPER_MARTIAL_GUARDIAN_SHOU,
    REAPER_MARTIAL_GUARDIAN_WARDEN,
    REAPER_MARTIAL_GUARDIAN_CUSTODIAN,
    REAPER_MARTIAL_GUARDIAN_DEFENDER,
    REAPER_MARTIAL_GUARDIAN_OVERSEER,
    REAPER_MARTIAL_GUARDIAN_VIGIL,
    REAPER_MARTIAL_GUARDIAN_WATCHER,
    REAPER_MARTIAL_GUARDIAN_PATROL,
    REAPER_MARTIAL_GUARDIAN_GATEKEEPER,
    REAPER_MARTIAL_GUARDIAN_SHOUWANGZHE,
    REAPER_MARTIAL_GUARDIAN_SAFEGUARD,
    REAPER_MARTIAL_GUARDIAN_MONITOR,
    REAPER_MARTIAL_GUARDIAN_OBSERVER,
    REAPER_MARTIAL_GUARDIAN_SHOUWEI,
    REAPER_MARTIAL_GUARDIAN_PROFILE_COUNT
} ReaperMartialGuardianProfileV1;

typedef enum {
    REAPER_MARTIAL_GUARDIAN_OK = 0,
    REAPER_MARTIAL_GUARDIAN_INVALID_ARGUMENT = 1,
    REAPER_MARTIAL_GUARDIAN_METRIC_OUT_OF_RANGE = 2
} ReaperMartialGuardianStatusV1;

typedef struct {
    uint8_t stance;
    uint8_t balance;
    uint8_t timing;
    uint8_t control;
    uint8_t awareness;
    uint8_t mobility;
    uint8_t weapon_skill;
    uint8_t discipline;
} ReaperMartialGuardianMetricsV1;

/*
 * Calculate one deterministic 0..100 training-fit score.
 * The output is left unchanged when validation fails.
 */
ReaperMartialGuardianStatusV1 reaper_martial_guardian_score_v1(
    ReaperMartialGuardianProfileV1 profile,
    const ReaperMartialGuardianMetricsV1 *metrics,
    uint8_t *score
);

/* Return the canonical lowercase profile identifier, or NULL when invalid. */
const char *reaper_martial_guardian_profile_name_v1(
    ReaperMartialGuardianProfileV1 profile
);

#ifdef __cplusplus
}
#endif

#endif
