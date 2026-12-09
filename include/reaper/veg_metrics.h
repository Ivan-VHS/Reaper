#ifndef REAPER_VEG_H
#define REAPER_VEG_H

#include <stddef.h>
#include <stdint.h>

#define REAPER_VEG_SCALE_BPS UINT32_C(10000)
#define REAPER_VEG_MAX_ITEMS 4096u

typedef enum {
    REAPER_VEG_OK = 0,
    REAPER_VEG_INVALID_ARGUMENT,
    REAPER_VEG_ZERO_DENOMINATOR,
    REAPER_VEG_OUT_OF_RANGE,
    REAPER_VEG_OVERFLOW,
    REAPER_VEG_EMPTY_INPUT,
    REAPER_VEG_TOO_MANY_ITEMS
} ReaperVegStatus;

ReaperVegStatus reaper_veg_ratio_bps(
    uint64_t numerator,
    uint64_t denominator,
    uint32_t *out
);

ReaperVegStatus reaper_veg_weighted_score_bps(
    const uint32_t *scores_bps,
    const uint64_t *weights,
    size_t count,
    uint32_t *out
);

const char *reaper_veg_status_name(ReaperVegStatus status);

#endif
