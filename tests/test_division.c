#include "reaper/division.h"

#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

static void expect_division(
    int64_t dividend, int64_t divisor, int64_t quotient, int64_t remainder
) {
    ReaperEuclideanResult result;
    assert(reaper_euclidean_divmod_i64(dividend, divisor, &result) == 0);
    assert(result.quotient == quotient);
    assert(result.remainder == remainder);
}

int main(void) {
    int exact = 0;
    ReaperPartitionPlan plan;
    size_t offset = 0U, count = 0U, cursor = 0U, total = 0U;
    size_t recommended = 0U;

    expect_division(17, 5, 3, 2);
    expect_division(-17, 5, -4, 3);
    expect_division(17, -5, -3, 2);
    expect_division(-17, -5, 4, 3);
    expect_division(INT64_MIN, 3, INT64_MIN / 3 - 1, 1);
    assert(reaper_euclidean_divmod_i64(1, 0, &(ReaperEuclideanResult){0}) != 0);
    assert(reaper_euclidean_divmod_i64(INT64_MIN, -1, &(ReaperEuclideanResult){0}) != 0);
    assert(reaper_is_divisible_i64(42, 7, &exact) == 0 && exact == 1);
    assert(reaper_is_divisible_i64(43, 7, &exact) == 0 && exact == 0);
    assert(reaper_is_divisible_i64(1, 0, &exact) != 0);

    assert(reaper_partition_plan_init(10U, 3U, &plan) == 0);
    for (size_t i = 0U; i < plan.partition_count; ++i) {
        assert(reaper_partition_plan_range(&plan, i, &offset, &count) == 0);
        assert(offset == cursor);
        cursor += count;
        total += count;
    }
    assert(total == 10U && cursor == 10U);
    assert(reaper_partition_plan_init(2U, 5U, &plan) == 0);
    assert(reaper_partition_plan_range(&plan, 4U, &offset, &count) == 0);
    assert(offset == 2U && count == 0U);
    assert(reaper_partition_plan_init(SIZE_MAX, 3U, &plan) == 0);
    assert(reaper_partition_plan_range(&plan, 2U, &offset, &count) == 0);
    assert(offset <= SIZE_MAX - count);
    assert(offset + count == SIZE_MAX);

    assert(reaper_partition_plan_init(1U, 0U, &plan) != 0);
    assert(reaper_partition_plan_range(&plan, 5U, &offset, &count) != 0);

    {
        ReaperPartitionPlan corrupted;
        offset = 17U;
        count = 23U;
        corrupted.item_count = 10U;
        corrupted.partition_count = 3U;
        corrupted.base_count = SIZE_MAX;
        corrupted.remainder_count = 2U;
        assert(reaper_partition_plan_range(&corrupted, 2U,
                                           &offset, &count) != 0);
        assert(offset == 17U && count == 23U);

        corrupted.base_count = 2U;
        corrupted.remainder_count = 1U;
        assert(reaper_partition_plan_range(&corrupted, 2U,
                                           &offset, &count) != 0);
        assert(offset == 17U && count == 23U);

        corrupted.base_count = 3U;
        corrupted.remainder_count = 3U;
        assert(reaper_partition_plan_range(&corrupted, 2U,
                                           &offset, &count) != 0);
        assert(offset == 17U && count == 23U);
    }

    assert(reaper_partition_plan_init(SIZE_MAX, 4U, &plan) == 0);
    assert(reaper_partition_plan_range(&plan, 3U, &offset, &count) == 0);
    assert(count <= SIZE_MAX - offset);

    assert(reaper_recommend_partition_count(10000U, 16U, 256U, &recommended) == 0);
    assert(recommended == 16U);
    assert(reaper_recommend_partition_count(100U, 16U, 256U, &recommended) == 0);
    assert(recommended == 1U);
    assert(reaper_recommend_partition_count(0U, 16U, 256U, &recommended) == 0);
    assert(recommended == 0U);
    assert(reaper_recommend_partition_count(10U, 0U, 1U, &recommended) != 0);

    puts("Reaper division and partition tests passed.");
    return 0;
}
