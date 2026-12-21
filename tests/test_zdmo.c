#include "reaper/zdmo.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static void test_zero_balance(void)
{
    int64_t result = INT64_C(99);
    assert(reaper_zdmo_zero_balance_i64(42, 42, &result) == REAPER_ZDMO_OK);
    assert(result == 0);
    assert(reaper_zdmo_zero_balance_i64(42, 41, &result) == REAPER_ZDMO_UNBALANCED);
    assert(result == 0);
    assert(reaper_zdmo_zero_balance_i64(1, 1, NULL) == REAPER_ZDMO_INVALID_ARGUMENT);
}

static void test_double_dash(void)
{
    int64_t result = 0;
    assert(reaper_zdmo_double_dash_i64(17, 5, &result) == REAPER_ZDMO_OK);
    assert(result == 7);
    assert(reaper_zdmo_double_dash_i64(INT64_MAX, -1, &result) == REAPER_ZDMO_OVERFLOW);
    assert(reaper_zdmo_double_dash_i64(INT64_MIN, 0, &result) == REAPER_ZDMO_OK);
    assert(result == INT64_MIN);
}

static void test_medal_assignment(void)
{
    ReaperZdmoMedaledI64 award;
    assert(reaper_zdmo_medal_assign_i64(
        7, REAPER_ZDMO_MEDAL_GOLD, "unit-test-gold",
        "all invariants hold", 123u, &award
    ) == REAPER_ZDMO_OK);
    assert(award.value == 7);
    assert(award.rank == REAPER_ZDMO_MEDAL_GOLD);
    assert(award.issued_at == 123u);
    assert(strcmp(award.medal_id, "unit-test-gold") == 0);
    assert(strcmp(award.reason, "all invariants hold") == 0);
    assert(reaper_zdmo_medal_assign_i64(
        7, (ReaperZdmoMedalRank)99, "bad", "bad", 0u, &award
    ) == REAPER_ZDMO_INVALID_ARGUMENT);
}

static void test_obscura_pool(void)
{
    ReaperZdmoObscuraPool pool;
    uint32_t first = 0u;
    uint32_t second = 0u;

    reaper_zdmo_obscura_init(&pool, 8u, 1u);
    assert(reaper_zdmo_obscura_reserve(
        &pool, 8u, 10u, 4u, "semantic-shadow", &first
    ) == REAPER_ZDMO_OK);
    assert(first != 0u);
    assert(pool.used_bytes == 8u && pool.active_entries == 1u);
    assert(reaper_zdmo_obscura_reserve(
        &pool, 1u, 10u, 4u, "over-budget", &second
    ) == REAPER_ZDMO_BUDGET_EXCEEDED);
    assert(reaper_zdmo_obscura_expire(&pool, 13u) == 0u);
    assert(reaper_zdmo_obscura_expire(&pool, 14u) == 1u);
    assert(pool.used_bytes == 0u && pool.active_entries == 0u);
    assert(reaper_zdmo_obscura_release(&pool, first) == REAPER_ZDMO_NOT_FOUND);
    reaper_zdmo_obscura_destroy(&pool);
}

int main(void)
{
    test_zero_balance();
    test_double_dash();
    test_medal_assignment();
    test_obscura_pool();
    puts("native ZDMO C17 contract tests passed");
    return 0;
}
