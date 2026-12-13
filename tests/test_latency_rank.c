#include "reaper/latency_rank.h"

#include <assert.h>
#include <stdint.h>

static void expect_rank(size_t count, unsigned percentile, size_t expected) {
    size_t rank = 0u;
    assert(reaper_latency_nearest_rank(count, percentile, &rank) == REAPER_LATENCY_RANK_OK);
    assert(rank == expected);
}

int main(void) {
    size_t rank = 99u;

    expect_rank(1u, 1u, 1u);
    expect_rank(1u, 100u, 1u);
    expect_rank(2u, 50u, 1u);
    expect_rank(5u, 50u, 3u);
    expect_rank(5u, 95u, 5u);
    expect_rank(5u, 99u, 5u);
    expect_rank(5u, 100u, 5u);

    assert(reaper_latency_nearest_rank(0u, 50u, &rank) == REAPER_LATENCY_RANK_E_ARGUMENT);
    assert(rank == 0u);
    assert(reaper_latency_nearest_rank(5u, 0u, &rank) == REAPER_LATENCY_RANK_E_PERCENT);
    assert(reaper_latency_nearest_rank(5u, 101u, &rank) == REAPER_LATENCY_RANK_E_PERCENT);
    assert(reaper_latency_nearest_rank(5u, 50u, NULL) == REAPER_LATENCY_RANK_E_ARGUMENT);

    rank = 0u;
    assert(reaper_latency_nearest_rank(SIZE_MAX, 99u, &rank) == REAPER_LATENCY_RANK_OK);
    assert(rank == (SIZE_MAX / 100u) * 99u + (((SIZE_MAX % 100u) * 99u + 99u) / 100u));

    return 0;
}
