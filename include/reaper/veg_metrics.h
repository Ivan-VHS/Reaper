#ifndef REAPER_VEG_METRICS_H
#define REAPER_VEG_METRICS_H

#include <stddef.h>
#include <stdint.h>

#define REAPER_VEG_METRICS_SCALE_BPS UINT32_C(10000)
#define REAPER_VEG_METRICS_MAX_ITEMS 4096u

typedef enum {
    REAPER_VEG_METRICS_OK = 0,
    REAPER_VEG_METRICS_INVALID_ARGUMENT,
    REAPER_VEG_METRICS_ZERO_DENOMINATOR,
    REAPER_VEG_METRICS_OUT_OF_RANGE,
    REAPER_VEG_METRICS_OVERFLOW,
    REAPER_VEG_METRICS_EMPTY_INPUT,
    REAPER_VEG_METRICS_TOO_MANY_ITEMS
} ReaperVegMetricsStatus;

ReaperVegMetricsStatus reaper_veg_ratio_bps(
    uint64_t numerator,
    uint64_t denominator,
    uint32_t *out
);

ReaperVegMetricsStatus reaper_veg_weighted_score_bps(
    const uint32_t *scores_bps,
    const uint64_t *weights,
    size_t count,
    uint32_t *out
);

const char *reaper_veg_metrics_status_name(ReaperVegMetricsStatus status);

#endif
