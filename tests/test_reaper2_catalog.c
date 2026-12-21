#include "reaper/reaper2_catalog.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_dependency_closure_and_stable_order(void) {
    /* 1 requires 0; 2 requires 0; 3 requires 1 and 2; 4 is independent. */
    const uint8_t dependencies[25] = {
        0U, 0U, 0U, 0U, 0U,
        1U, 0U, 0U, 0U, 0U,
        1U, 0U, 0U, 0U, 0U,
        0U, 1U, 1U, 0U, 0U,
        0U, 0U, 0U, 0U, 0U
    };
    const size_t requested[] = { 3U };
    uint8_t selected[5];
    uint8_t visited[5];
    size_t order[5];
    size_t count = 0U;
    ReaperSystemError error = {0};
    assert(reaper_system_package_selection_plan(
        5U, dependencies, sizeof dependencies, requested, 1U,
        selected, 5U, visited, 5U, order, 5U, &count, &error
    ) == REAPER_SYSTEM_OK);
    assert(count == 4U);
    assert(selected[0] == 1U && selected[1] == 1U && selected[2] == 1U);
    assert(selected[3] == 1U && selected[4] == 0U);
    assert(order[0] == 0U && order[1] == 1U && order[2] == 2U && order[3] == 3U);
}

static void test_independent_selection_and_validation(void) {
    const uint8_t dependencies[9] = {
        0U, 0U, 0U,
        0U, 0U, 0U,
        0U, 0U, 0U
    };
    const size_t requested[] = { 2U, 0U };
    uint8_t selected[3];
    uint8_t visited[3];
    size_t order[3];
    size_t count = 0U;
    ReaperSystemError error = {0};
    assert(reaper_system_package_selection_plan(
        3U, dependencies, sizeof dependencies, requested, 2U,
        selected, 3U, visited, 3U, order, 3U, &count, &error
    ) == REAPER_SYSTEM_OK);
    assert(count == 2U && order[0] == 0U && order[1] == 2U);

    const size_t duplicate[] = { 1U, 1U };
    assert(reaper_system_package_selection_plan(
        3U, dependencies, sizeof dependencies, duplicate, 2U,
        selected, 3U, visited, 3U, order, 3U, &count, &error
    ) == REAPER_SYSTEM_INVALID_FORMAT);
    assert(count == 0U && selected[0] == 0U && selected[1] == 0U);
    const size_t out_of_range[] = { 3U };
    assert(reaper_system_package_selection_plan(
        3U, dependencies, sizeof dependencies, out_of_range, 1U,
        selected, 3U, visited, 3U, order, 3U, &count, &error
    ) == REAPER_SYSTEM_OUT_OF_RANGE);
}

static void test_cycles_and_capacity(void) {
    const uint8_t cycle[4] = { 0U, 1U, 1U, 0U };
    const size_t requested[] = { 0U };
    uint8_t selected[2];
    uint8_t visited[2];
    size_t order[2];
    size_t count = 0U;
    ReaperSystemError error = {0};
    assert(reaper_system_package_selection_plan(
        2U, cycle, sizeof cycle, requested, 1U,
        selected, 2U, visited, 2U, order, 2U, &count, &error
    ) == REAPER_SYSTEM_DEPENDENCY_CYCLE);
    assert(count == 0U && selected[0] == 0U && selected[1] == 0U);
    const uint8_t empty[] = { 0U };
    assert(reaper_system_package_selection_plan(
        1U, empty, sizeof empty, requested, 1U,
        selected, 0U, visited, 2U, order, 2U, &count, &error
    ) == REAPER_SYSTEM_INVALID_ARGUMENT);
}

int main(void) {
    test_dependency_closure_and_stable_order();
    test_independent_selection_and_validation();
    test_cycles_and_capacity();
    puts("Reaper2 native catalog selection tests passed");
    return 0;
}
