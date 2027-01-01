#ifndef REAPER_LATENCY_RANK_H
#define REAPER_LATENCY_RANK_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    REAPER_LATENCY_RANK_OK = 0,
    REAPER_LATENCY_RANK_E_ARGUMENT = 1,
    REAPER_LATENCY_RANK_E_PERCENT = 2
} ReaperLatencyRankStatus;

/*
 * Returns the one-based nearest-rank position for an integer percentile
 * in [1, 100]. The result is ceil(sample_count * percentile / 100).
 */
ReaperLatencyRankStatus reaper_latency_nearest_rank(
    size_t sample_count,
    unsigned percentile,
    size_t *one_based_rank
);

#ifdef __cplusplus
}
#endif

#endif
