#include "reaper/martial_guardian.h"

#include <stddef.h>

#define REAPER_MARTIAL_GUARDIAN_METRIC_COUNT 8u
#define REAPER_MARTIAL_GUARDIAN_WEIGHT_TOTAL 100u

static const uint8_t profile_weights[REAPER_MARTIAL_GUARDIAN_PROFILE_COUNT]
                                    [REAPER_MARTIAL_GUARDIAN_METRIC_COUNT] = {
    {16u, 14u, 12u, 16u, 10u, 8u, 4u, 20u},
    {10u, 10u, 14u, 14u, 20u, 8u, 4u, 20u},
    {8u, 8u, 12u, 10u, 28u, 14u, 4u, 16u},
    {14u, 12u, 20u, 16u, 10u, 8u, 4u, 16u},
    {20u, 16u, 10u, 18u, 8u, 6u, 4u, 18u},
    {14u, 16u, 12u, 20u, 16u, 8u, 2u, 12u},
    {16u, 18u, 10u, 18u, 10u, 8u, 2u, 18u},
    {10u, 12u, 18u, 12u, 10u, 12u, 20u, 6u},
    {20u, 14u, 10u, 16u, 10u, 6u, 2u, 22u},
    {12u, 12u, 18u, 18u, 10u, 8u, 14u, 8u},
    {12u, 10u, 10u, 14u, 18u, 6u, 4u, 26u},
    {10u, 14u, 20u, 20u, 10u, 10u, 2u, 14u},
    {12u, 16u, 16u, 20u, 12u, 10u, 0u, 14u},
    {10u, 12u, 14u, 14u, 18u, 16u, 2u, 14u},
    {16u, 14u, 14u, 20u, 16u, 8u, 2u, 10u},
    {8u, 10u, 14u, 12u, 24u, 14u, 4u, 14u},
    {12u, 12u, 16u, 16u, 8u, 8u, 14u, 14u},
    {10u, 10u, 16u, 14u, 18u, 8u, 16u, 8u},
    {14u, 12u, 14u, 14u, 12u, 8u, 8u, 18u},
    {14u, 16u, 10u, 18u, 12u, 8u, 2u, 20u}
};

static const char *const profile_names[REAPER_MARTIAL_GUARDIAN_PROFILE_COUNT] = {
    "guardian",
    "watchman",
    "lookout",
    "sentry",
    "guard",
    "protector",
    "shou",
    "warden",
    "custodian",
    "defender",
    "overseer",
    "vigil",
    "watcher",
    "patrol",
    "gatekeeper",
    "shouwangzhe",
    "safeguard",
    "monitor",
    "observer",
    "shouwei"
};

static void metrics_to_values(
    const ReaperMartialGuardianMetricsV1 *metrics,
    uint8_t values[REAPER_MARTIAL_GUARDIAN_METRIC_COUNT])
{
    values[0] = metrics->stance;
    values[1] = metrics->balance;
    values[2] = metrics->timing;
    values[3] = metrics->control;
    values[4] = metrics->awareness;
    values[5] = metrics->mobility;
    values[6] = metrics->weapon_skill;
    values[7] = metrics->discipline;
}

const char *reaper_martial_guardian_profile_name_v1(
    ReaperMartialGuardianProfileV1 profile)
{
    const unsigned int profile_index = (unsigned int)profile;

    if (profile_index >= (unsigned int)REAPER_MARTIAL_GUARDIAN_PROFILE_COUNT) {
        return NULL;
    }

    return profile_names[profile_index];
}

ReaperMartialGuardianStatusV1 reaper_martial_guardian_score_v1(
    ReaperMartialGuardianProfileV1 profile,
    const ReaperMartialGuardianMetricsV1 *metrics,
    uint8_t *score)
{
    const unsigned int profile_index = (unsigned int)profile;
    uint8_t values[REAPER_MARTIAL_GUARDIAN_METRIC_COUNT];
    uint32_t weighted_sum = 0u;
    size_t metric_index;

    if (metrics == NULL || score == NULL ||
        profile_index >= (unsigned int)REAPER_MARTIAL_GUARDIAN_PROFILE_COUNT) {
        return REAPER_MARTIAL_GUARDIAN_INVALID_ARGUMENT;
    }

    metrics_to_values(metrics, values);
    for (metric_index = 0u;
         metric_index < REAPER_MARTIAL_GUARDIAN_METRIC_COUNT;
         ++metric_index) {
        const uint8_t value = values[metric_index];
        const uint8_t weight = profile_weights[profile_index][metric_index];

        if (value > REAPER_MARTIAL_GUARDIAN_SCORE_MAX) {
            return REAPER_MARTIAL_GUARDIAN_METRIC_OUT_OF_RANGE;
        }

        weighted_sum += (uint32_t)value * (uint32_t)weight;
    }

    *score = (uint8_t)(weighted_sum / REAPER_MARTIAL_GUARDIAN_WEIGHT_TOTAL);
    return REAPER_MARTIAL_GUARDIAN_OK;
}
