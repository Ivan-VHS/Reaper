#include "reaper/veg_metrics.h"

#include <stdint.h>

static uint64_t reaper_veg_round_threshold(uint64_t denominator)
{
    return denominator / UINT64_C(2) + denominator % UINT64_C(2);
}

ReaperVegMetricsStatus reaper_veg_ratio_bps(
    uint64_t numerator,
    uint64_t denominator,
    uint32_t *out
)
{
    uint64_t remainder = UINT64_C(0);
    uint32_t scaled = UINT32_C(0);

    if (out == NULL) {
        return REAPER_VEG_METRICS_INVALID_ARGUMENT;
    }
    *out = UINT32_C(0);

    if (denominator == UINT64_C(0)) {
        return REAPER_VEG_METRICS_ZERO_DENOMINATOR;
    }
    if (numerator > denominator) {
        return REAPER_VEG_METRICS_OUT_OF_RANGE;
    }

    for (uint32_t i = UINT32_C(0); i < REAPER_VEG_METRICS_SCALE_BPS; ++i) {
        uint64_t distance = denominator - numerator;
        if (remainder >= distance) {
            remainder -= distance;
            ++scaled;
        } else {
            remainder += numerator;
        }
    }

    if (remainder >= reaper_veg_round_threshold(denominator) &&
        scaled < REAPER_VEG_METRICS_SCALE_BPS) {
        ++scaled;
    }

    *out = scaled;
    return REAPER_VEG_METRICS_OK;
}

ReaperVegMetricsStatus reaper_veg_weighted_score_bps(
    const uint32_t *scores_bps,
    const uint64_t *weights,
    size_t count,
    uint32_t *out
)
{
    uint64_t weighted_sum = UINT64_C(0);
    uint64_t total_weight = UINT64_C(0);

    if (out == NULL) {
        return REAPER_VEG_METRICS_INVALID_ARGUMENT;
    }
    *out = UINT32_C(0);

    if (scores_bps == NULL || weights == NULL) {
        return REAPER_VEG_METRICS_INVALID_ARGUMENT;
    }
    if (count == 0u) {
        return REAPER_VEG_METRICS_EMPTY_INPUT;
    }
    if (count > REAPER_VEG_METRICS_MAX_ITEMS) {
        return REAPER_VEG_METRICS_TOO_MANY_ITEMS;
    }

    for (size_t i = 0u; i < count; ++i) {
        uint64_t score = (uint64_t)scores_bps[i];
        uint64_t weight = weights[i];
        uint64_t product;

        if (score > (uint64_t)REAPER_VEG_METRICS_SCALE_BPS) {
            return REAPER_VEG_METRICS_OUT_OF_RANGE;
        }
        if (score != UINT64_C(0) && weight > UINT64_MAX / score) {
            return REAPER_VEG_METRICS_OVERFLOW;
        }
        product = score * weight;
        if (weighted_sum > UINT64_MAX - product) {
            return REAPER_VEG_METRICS_OVERFLOW;
        }
        weighted_sum += product;

        if (total_weight > UINT64_MAX - weight) {
            return REAPER_VEG_METRICS_OVERFLOW;
        }
        total_weight += weight;
    }

    if (total_weight == UINT64_C(0)) {
        return REAPER_VEG_METRICS_ZERO_DENOMINATOR;
    }

    {
        uint64_t quotient = weighted_sum / total_weight;
        uint64_t remainder = weighted_sum % total_weight;
        if (remainder >= reaper_veg_round_threshold(total_weight)) {
            ++quotient;
        }
        if (quotient > (uint64_t)REAPER_VEG_METRICS_SCALE_BPS) {
            return REAPER_VEG_METRICS_OUT_OF_RANGE;
        }
        *out = (uint32_t)quotient;
    }

    return REAPER_VEG_METRICS_OK;
}

const char *reaper_veg_metrics_status_name(ReaperVegMetricsStatus status)
{
    switch (status) {
    case REAPER_VEG_METRICS_OK: return "ok";
    case REAPER_VEG_METRICS_INVALID_ARGUMENT: return "invalid_argument";
    case REAPER_VEG_METRICS_ZERO_DENOMINATOR: return "zero_denominator";
    case REAPER_VEG_METRICS_OUT_OF_RANGE: return "out_of_range";
    case REAPER_VEG_METRICS_OVERFLOW: return "overflow";
    case REAPER_VEG_METRICS_EMPTY_INPUT: return "empty_input";
    case REAPER_VEG_METRICS_TOO_MANY_ITEMS: return "too_many_items";
    default: return "unknown_status";
    }
}
