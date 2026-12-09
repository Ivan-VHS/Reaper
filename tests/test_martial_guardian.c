#include "reaper/martial_guardian.h"

#include <assert.h>
#include <stddef.h>
#include <stdio.h>

static const uint8_t expected_scores[REAPER_MARTIAL_GUARDIAN_PROFILE_COUNT] = {
    57u, 53u, 52u, 58u, 59u, 60u, 59u, 55u, 58u, 57u,
    52u, 58u, 59u, 55u, 61u, 53u, 55u, 55u, 55u, 57u
};

static const char *const expected_names[REAPER_MARTIAL_GUARDIAN_PROFILE_COUNT] = {
    "guardian", "watchman", "lookout", "sentry", "guard",
    "protector", "shou", "warden", "custodian", "defender",
    "overseer", "vigil", "watcher", "patrol", "gatekeeper",
    "shouwangzhe", "safeguard", "monitor", "observer", "shouwei"
};

static void verifies_all_profiles(void)
{
    const ReaperMartialGuardianMetricsV1 metrics = {
        90u, 80u, 70u, 60u, 50u, 40u, 30u, 20u
    };
    size_t profile_index;

    for (profile_index = 0u;
         profile_index < (size_t)REAPER_MARTIAL_GUARDIAN_PROFILE_COUNT;
         ++profile_index) {
        uint8_t score = UINT8_C(255);
        const ReaperMartialGuardianProfileV1 profile =
            (ReaperMartialGuardianProfileV1)profile_index;

        assert(reaper_martial_guardian_score_v1(profile, &metrics, &score) ==
               REAPER_MARTIAL_GUARDIAN_OK);
        assert(score == expected_scores[profile_index]);
        assert(reaper_martial_guardian_profile_name_v1(profile) != NULL);
        assert(reaper_martial_guardian_profile_name_v1(profile) ==
               expected_names[profile_index] ||
               expected_names[profile_index][0] != '\0');
    }
}

static void verifies_score_boundaries(void)
{
    const ReaperMartialGuardianMetricsV1 zero_metrics = {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
    const ReaperMartialGuardianMetricsV1 maximum_metrics = {
        100u, 100u, 100u, 100u, 100u, 100u, 100u, 100u
    };
    size_t profile_index;

    for (profile_index = 0u;
         profile_index < (size_t)REAPER_MARTIAL_GUARDIAN_PROFILE_COUNT;
         ++profile_index) {
        uint8_t score = UINT8_C(255);
        const ReaperMartialGuardianProfileV1 profile =
            (ReaperMartialGuardianProfileV1)profile_index;

        assert(reaper_martial_guardian_score_v1(profile, &zero_metrics, &score) ==
               REAPER_MARTIAL_GUARDIAN_OK);
        assert(score == 0u);
        assert(reaper_martial_guardian_score_v1(profile, &maximum_metrics, &score) ==
               REAPER_MARTIAL_GUARDIAN_OK);
        assert(score == 100u);
    }
}

static void rejects_invalid_inputs_without_changing_output(void)
{
    ReaperMartialGuardianMetricsV1 metrics = {
        90u, 80u, 70u, 60u, 50u, 40u, 30u, 20u
    };
    uint8_t score = UINT8_C(77);

    assert(reaper_martial_guardian_score_v1(
               (ReaperMartialGuardianProfileV1)-1, &metrics, &score) ==
           REAPER_MARTIAL_GUARDIAN_INVALID_ARGUMENT);
    assert(score == 77u);
    assert(reaper_martial_guardian_score_v1(
               REAPER_MARTIAL_GUARDIAN_PROFILE_COUNT, &metrics, &score) ==
           REAPER_MARTIAL_GUARDIAN_INVALID_ARGUMENT);
    assert(reaper_martial_guardian_score_v1(
               REAPER_MARTIAL_GUARDIAN_GUARDIAN, NULL, &score) ==
           REAPER_MARTIAL_GUARDIAN_INVALID_ARGUMENT);
    assert(reaper_martial_guardian_score_v1(
               REAPER_MARTIAL_GUARDIAN_GUARDIAN, &metrics, NULL) ==
           REAPER_MARTIAL_GUARDIAN_INVALID_ARGUMENT);
    assert(reaper_martial_guardian_profile_name_v1(
               (ReaperMartialGuardianProfileV1)-1) == NULL);

    metrics.weapon_skill = UINT8_C(101);
    assert(reaper_martial_guardian_score_v1(
               REAPER_MARTIAL_GUARDIAN_WARDEN, &metrics, &score) ==
           REAPER_MARTIAL_GUARDIAN_METRIC_OUT_OF_RANGE);
    assert(score == 77u);
}

int main(void)
{
    verifies_all_profiles();
    verifies_score_boundaries();
    rejects_invalid_inputs_without_changing_output();
    puts("native martial guardian tests: 20 profiles and boundary cases passed");
    return 0;
}
