#include "reaper/veg_metrics.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_ratio_boundaries(void)
{
    uint32_t value = UINT32_MAX;

    assert(reaper_veg_ratio_bps(UINT64_C(0), UINT64_C(1), &value) == REAPER_VEG_METRICS_OK);
    assert(value == UINT32_C(0));
    assert(reaper_veg_ratio_bps(UINT64_C(1), UINT64_C(2), &value) == REAPER_VEG_METRICS_OK);
    assert(value == UINT32_C(5000));
    assert(reaper_veg_ratio_bps(UINT64_C(1), UINT64_C(6), &value) == REAPER_VEG_METRICS_OK);
    assert(value == UINT32_C(1667));
    assert(reaper_veg_ratio_bps(UINT64_C(1), UINT64_C(20000), &value) == REAPER_VEG_METRICS_OK);
    assert(value == UINT32_C(1));
    assert(reaper_veg_ratio_bps(UINT64_C(1), UINT64_C(1), &value) == REAPER_VEG_METRICS_OK);
    assert(value == REAPER_VEG_METRICS_SCALE_BPS);
}

static void test_ratio_failures(void)
{
    uint32_t value = UINT32_MAX;

    assert(reaper_veg_ratio_bps(UINT64_C(1), UINT64_C(0), &value) == REAPER_VEG_METRICS_ZERO_DENOMINATOR);
    assert(value == UINT32_C(0));
    value = UINT32_MAX;
    assert(reaper_veg_ratio_bps(UINT64_C(2), UINT64_C(1), &value) == REAPER_VEG_METRICS_OUT_OF_RANGE);
    assert(value == UINT32_C(0));
    assert(reaper_veg_ratio_bps(UINT64_C(1), UINT64_C(2), NULL) == REAPER_VEG_METRICS_INVALID_ARGUMENT);
}

static void test_weighted_score(void)
{
    const uint32_t scores[] = { UINT32_C(10000), UINT32_C(0) };
    const uint64_t weights[] = { UINT64_C(1), UINT64_C(1) };
    const uint32_t fractional_scores[] = { UINT32_C(1), UINT32_C(0) };
    const uint64_t fractional_weights[] = { UINT64_C(2), UINT64_C(1) };
    uint32_t value = UINT32_MAX;

    assert(reaper_veg_weighted_score_bps(scores, weights, 2u, &value) == REAPER_VEG_METRICS_OK);
    assert(value == UINT32_C(5000));
    assert(reaper_veg_weighted_score_bps(
        fractional_scores, fractional_weights, 2u, &value
    ) == REAPER_VEG_METRICS_OK);
    assert(value == UINT32_C(1));
}

static void test_weighted_score_failures(void)
{
    const uint32_t invalid_scores[] = { UINT32_C(10001) };
    const uint64_t one_weight[] = { UINT64_C(1) };
    const uint32_t valid_scores[] = { UINT32_C(10000) };
    const uint64_t huge_weights[] = { UINT64_MAX };
    const uint32_t zero_score[] = { UINT32_C(0) };
    const uint64_t zero_weight[] = { UINT64_C(0) };
    static const uint32_t too_many_scores[REAPER_VEG_METRICS_MAX_ITEMS + 1u] = { UINT32_C(0) };
    static const uint64_t too_many_weights[REAPER_VEG_METRICS_MAX_ITEMS + 1u] = { UINT64_C(1) };
    uint32_t value = UINT32_MAX;

    assert(reaper_veg_weighted_score_bps(valid_scores, one_weight, 0u, &value) == REAPER_VEG_METRICS_EMPTY_INPUT);
    assert(value == UINT32_C(0));
    assert(reaper_veg_weighted_score_bps(invalid_scores, one_weight, 1u, &value) == REAPER_VEG_METRICS_OUT_OF_RANGE);
    assert(reaper_veg_weighted_score_bps(valid_scores, huge_weights, 1u, &value) == REAPER_VEG_METRICS_OVERFLOW);
    assert(reaper_veg_weighted_score_bps(valid_scores, one_weight, 1u, NULL) == REAPER_VEG_METRICS_INVALID_ARGUMENT);
    assert(reaper_veg_weighted_score_bps(NULL, one_weight, 1u, &value) == REAPER_VEG_METRICS_INVALID_ARGUMENT);
    assert(reaper_veg_weighted_score_bps(valid_scores, NULL, 1u, &value) == REAPER_VEG_METRICS_INVALID_ARGUMENT);
    assert(reaper_veg_weighted_score_bps(zero_score, zero_weight, 1u, &value) == REAPER_VEG_METRICS_ZERO_DENOMINATOR);
    assert(reaper_veg_weighted_score_bps(
        too_many_scores, too_many_weights, REAPER_VEG_METRICS_MAX_ITEMS + 1u, &value
    ) == REAPER_VEG_METRICS_TOO_MANY_ITEMS);
}

int main(void)
{
    test_ratio_boundaries();
    test_ratio_failures();
    test_weighted_score();
    test_weighted_score_failures();
    assert(reaper_veg_metrics_status_name(REAPER_VEG_METRICS_OK)[0] == 'o');
    puts("native veg-metrics tests: 4 groups passed");
    return 0;
}
