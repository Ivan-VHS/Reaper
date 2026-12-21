#include "reaper/latency_rank.h"

ReaperLatencyRankStatus reaper_latency_nearest_rank(
    size_t sample_count,
    unsigned percentile,
    size_t *one_based_rank
) {
    size_t whole;
    size_t remainder;
    size_t fractional_product;
    size_t fractional_rank;
    size_t rank;

    if (one_based_rank == NULL) {
        return REAPER_LATENCY_RANK_E_ARGUMENT;
    }

    *one_based_rank = 0u;
    if (sample_count == 0u) {
        return REAPER_LATENCY_RANK_E_ARGUMENT;
    }
    if (percentile == 0u || percentile > 100u) {
        return REAPER_LATENCY_RANK_E_PERCENT;
    }

    /*
     * Split before multiplication so sample_count * percentile cannot
     * overflow size_t. remainder is below 100, so this product is <= 9900.
     */
    whole = sample_count / 100u;
    remainder = sample_count % 100u;
    fractional_product = remainder * (size_t)percentile;
    fractional_rank = (fractional_product + 99u) / 100u;
    rank = whole * (size_t)percentile + fractional_rank;

    if (rank == 0u || rank > sample_count) {
        return REAPER_LATENCY_RANK_E_ARGUMENT;
    }

    *one_based_rank = rank;
    return REAPER_LATENCY_RANK_OK;
}
