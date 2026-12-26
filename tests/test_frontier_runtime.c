#include "reaper/frontier.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static int ledger_equal(const ReaperFrontierLedger *first, const ReaperFrontierLedger *second)
{
    if (first->generation != second->generation) {
        return 0;
    }
    for (size_t index = 0u; index < REAPER_FRONTIER_RESOURCE_COUNT; ++index) {
        if (first->available[index] != second->available[index] ||
            first->reserved[index] != second->reserved[index] ||
            first->consumed[index] != second->consumed[index]) {
            return 0;
        }
    }
    return 1;
}

static int rng_equal(const ReaperFrontierRng *first, const ReaperFrontierRng *second)
{
    return first->state == second->state && first->draws == second->draws;
}

static int meters_equal(const ReaperFrontierMeters *first, const ReaperFrontierMeters *second)
{
    if (first->tick != second->tick) {
        return 0;
    }
    for (size_t index = 0u; index < REAPER_FRONTIER_METER_COUNT; ++index) {
        if (first->meters[index] != second->meters[index]) {
            return 0;
        }
    }
    return 1;
}

static void test_ledger_transitions_are_atomic(void)
{
    ReaperFrontierLedger ledger = {0};
    ReaperFrontierLedger before = {0};

    assert(reaper_frontier_ledger_init(&ledger) == REAPER_FRONTIER_OK);
    assert(reaper_frontier_ledger_valid(&ledger));
    assert(ledger.generation == 1u);
    assert(reaper_frontier_ledger_credit(
        &ledger, REAPER_FRONTIER_WATER, 20u) == REAPER_FRONTIER_OK);
    assert(reaper_frontier_ledger_reserve(
        &ledger, REAPER_FRONTIER_WATER, 8u) == REAPER_FRONTIER_OK);
    assert(ledger.available[REAPER_FRONTIER_WATER] == 12u);
    assert(ledger.reserved[REAPER_FRONTIER_WATER] == 8u);

    before = ledger;
    assert(reaper_frontier_ledger_reserve(
        &ledger, REAPER_FRONTIER_WATER, 13u) ==
        REAPER_FRONTIER_INSUFFICIENT_RESOURCE);
    assert(ledger_equal(&ledger, &before));

    assert(reaper_frontier_ledger_commit(
        &ledger, REAPER_FRONTIER_WATER, 6u) == REAPER_FRONTIER_OK);
    assert(ledger.reserved[REAPER_FRONTIER_WATER] == 2u);
    assert(ledger.consumed[REAPER_FRONTIER_WATER] == 6u);
    assert(reaper_frontier_ledger_release(
        &ledger, REAPER_FRONTIER_WATER, 2u) == REAPER_FRONTIER_OK);
    assert(ledger.available[REAPER_FRONTIER_WATER] == 14u);
    assert(ledger.reserved[REAPER_FRONTIER_WATER] == 0u);

    before = ledger;
    assert(reaper_frontier_ledger_credit(
        &ledger, REAPER_FRONTIER_WATER, UINT64_MAX) ==
        REAPER_FRONTIER_OVERFLOW);
    assert(memcmp(&ledger, &before, sizeof(ledger)) == 0);
    assert(reaper_frontier_ledger_credit(
        &ledger, (ReaperFrontierResource)99, 1u) ==
        REAPER_FRONTIER_OUT_OF_RANGE);
    assert(memcmp(&ledger, &before, sizeof(ledger)) == 0);
    assert(reaper_frontier_ledger_init(NULL) ==
        REAPER_FRONTIER_INVALID_ARGUMENT);
}

static void test_random_stream_is_reproducible_and_bounded(void)
{
    ReaperFrontierRng first = {0};
    ReaperFrontierRng second = {0};
    ReaperFrontierRng before = {0};
    uint32_t first_roll = 0u;
    uint32_t second_roll = 0u;
    uint32_t untouched = 777u;

    assert(reaper_frontier_rng_seed(&first, UINT64_C(0xF00DCAFE)) ==
        REAPER_FRONTIER_OK);
    assert(reaper_frontier_rng_seed(&second, UINT64_C(0xF00DCAFE)) ==
        REAPER_FRONTIER_OK);

    for (unsigned int index = 0u; index < 512u; ++index) {
        assert(reaper_frontier_rng_roll(&first, 6u, &first_roll) ==
            REAPER_FRONTIER_OK);
        assert(reaper_frontier_rng_roll(&second, 6u, &second_roll) ==
            REAPER_FRONTIER_OK);
        assert(first_roll >= 1u && first_roll <= 6u);
        assert(first_roll == second_roll);
    }

    before = first;
    assert(reaper_frontier_rng_bounded(&first, 0u, &untouched) ==
        REAPER_FRONTIER_OUT_OF_RANGE);
    assert(untouched == 777u);
    assert(rng_equal(&first, &before));
    assert(reaper_frontier_rng_roll(&first, 1u, &untouched) ==
        REAPER_FRONTIER_OUT_OF_RANGE);
    assert(untouched == 777u);
    assert(memcmp(&first, &before, sizeof(first)) == 0);
    assert(reaper_frontier_rng_seed(NULL, 1u) ==
        REAPER_FRONTIER_INVALID_ARGUMENT);
}

static void test_meter_steps_are_bounded_and_failure_atomic(void)
{
    ReaperFrontierMeters before = {{1000u, 1000u, 1000u, 1000u, 1000u}, 7u};
    ReaperFrontierMeters after = {{0u, 0u, 0u, 0u, 0u}, 0u};
    ReaperFrontierMeters untouched = after;
    ReaperFrontierForcing forcing = {
        {100u, 50u, 500u, 300u, 100u},
        {0u, 0u, 100u, 200u, 50u}
    };

    assert(reaper_frontier_advance(&before, &forcing, 2u, &after) ==
        REAPER_FRONTIER_OK);
    assert(after.tick == 9u);
    assert(after.meters[0] == 800u);
    assert(after.meters[1] == 900u);
    assert(after.meters[2] == 200u);
    assert(after.meters[3] == 800u);
    assert(after.meters[4] == 900u);

    untouched = after;
    forcing.drain_per_tick[0] = 1001u;
    assert(reaper_frontier_advance(&after, &forcing, 1u, &after) ==
        REAPER_FRONTIER_OUT_OF_RANGE);
    assert(meters_equal(&after, &untouched));

    forcing.drain_per_tick[0] = 0u;
    assert(reaper_frontier_advance(&after, &forcing, 0u, &after) ==
        REAPER_FRONTIER_OUT_OF_RANGE);
    assert(memcmp(&after, &untouched, sizeof(after)) == 0);

    after.tick = UINT64_MAX;
    untouched = after;
    assert(reaper_frontier_advance(&after, &forcing, 1u, &after) ==
        REAPER_FRONTIER_OVERFLOW);
    assert(memcmp(&after, &untouched, sizeof(after)) == 0);
    assert(!reaper_frontier_meters_valid(NULL));
    assert(!reaper_frontier_forcing_valid(NULL));
}

static void test_perception_and_archetype_contracts(void)
{
    ReaperFrontierPerception clear_scene = {1000u, 1000u, 1000u, 1000u, 0u};
    ReaperFrontierPerception obscured_scene = {0u, 0u, 0u, 0u, 1000u};
    uint16_t score = 123u;

    assert(reaper_frontier_perception_score(&clear_scene, &score) ==
        REAPER_FRONTIER_OK);
    assert(score == 1000u);
    assert(reaper_frontier_perception_score(&obscured_scene, &score) ==
        REAPER_FRONTIER_OK);
    assert(score == 0u);

    clear_scene.light_permille = 1001u;
    score = 123u;
    assert(reaper_frontier_perception_score(&clear_scene, &score) ==
        REAPER_FRONTIER_OUT_OF_RANGE);
    assert(score == 123u);
    assert(reaper_frontier_perception_score(NULL, &score) ==
        REAPER_FRONTIER_INVALID_ARGUMENT);
    assert(reaper_frontier_archetype_valid(REAPER_FRONTIER_ARCHETYPE_SCOUT));
    assert(reaper_frontier_archetype_valid(REAPER_FRONTIER_ARCHETYPE_WARDEN));
    assert(!reaper_frontier_archetype_valid(
        (ReaperFrontierArchetype)REAPER_FRONTIER_ARCHETYPE_COUNT));
}

int main(void)
{
    test_ledger_transitions_are_atomic();
    test_random_stream_is_reproducible_and_bounded();
    test_meter_steps_are_bounded_and_failure_atomic();
    test_perception_and_archetype_contracts();
    puts("frontier-runtime-v1: PASS");
    return 0;
}
