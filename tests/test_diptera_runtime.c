#include "reaper/diptera_runtime.h"

#include <assert.h>
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static void test_facet_and_pool_plans(void) {
    ReaperDipteraRange facets[3] = {{99U, 99U}, {99U, 99U}, {99U, 99U}};
    assert(reaper_diptera_facet_plan(8U, 3U, facets, 3U) == REAPER_DIPTERA_OK);
    assert(facets[0].offset == 0U && facets[0].count == 3U);
    assert(facets[1].offset == 3U && facets[1].count == 3U);
    assert(facets[2].offset == 6U && facets[2].count == 2U);

    ReaperDipteraRange untouched[2] = {{7U, 8U}, {9U, 10U}};
    assert(reaper_diptera_facet_plan(8U, 2U, untouched, 1U)
           == REAPER_DIPTERA_CAPACITY);
    assert(untouched[0].offset == 7U && untouched[1].count == 10U);
    assert(reaper_diptera_facet_plan(0U, 0U, facets, 3U)
           == REAPER_DIPTERA_INVALID_ARGUMENT);

    ReaperDipteraWorker workers[4] = {{0U, 0U, 0U}};
    assert(reaper_diptera_pool_plan(2U, 4U, workers, 4U) == REAPER_DIPTERA_OK);
    assert(workers[0].worker_index == 0U && workers[0].offset == 0U && workers[0].count == 1U);
    assert(workers[1].worker_index == 1U && workers[1].offset == 1U && workers[1].count == 1U);
    assert(workers[2].worker_index == 2U && workers[2].offset == 2U && workers[2].count == 0U);
    assert(workers[3].worker_index == 3U && workers[3].offset == 2U && workers[3].count == 0U);
}

static void test_retry_delay(void) {
    uint32_t delay = 0U;
    assert(reaper_diptera_retry_delay(0U, 100U, 1000U, &delay) == REAPER_DIPTERA_OK);
    assert(delay == 100U);
    assert(reaper_diptera_retry_delay(3U, 100U, 1000U, &delay) == REAPER_DIPTERA_OK);
    assert(delay == 800U);
    assert(reaper_diptera_retry_delay(UINT32_MAX, 100U, 1000U, &delay) == REAPER_DIPTERA_OK);
    assert(delay == 1000U);
    assert(reaper_diptera_retry_delay(0U, 0U, 1000U, &delay)
           == REAPER_DIPTERA_INVALID_ARGUMENT);
}

static void test_scope_drift(void) {
    double drift = -1.0;
    int stable = -1;
    assert(reaper_diptera_scope_drift(100.0, 102.0, 2.0, &drift, &stable)
           == REAPER_DIPTERA_OK);
    assert(drift == 2.0 && stable == 1);
    assert(reaper_diptera_scope_drift(100.0, 102.0, 1.0, &drift, &stable)
           == REAPER_DIPTERA_OK);
    assert(drift == 2.0 && stable == 0);
    assert(reaper_diptera_scope_drift(NAN, 0.0, 1.0, &drift, &stable)
           == REAPER_DIPTERA_INVALID_ARGUMENT);
    assert(reaper_diptera_scope_drift(DBL_MAX, -DBL_MAX, 0.0, &drift, &stable)
           == REAPER_DIPTERA_OVERFLOW);
}

static void test_saccade_transition(void) {
    int changed = -1;
    assert(reaper_diptera_saccade_transition("pool", "pool", &changed)
           == REAPER_DIPTERA_OK);
    assert(changed == 0);
    assert(reaper_diptera_saccade_transition("pool", "dns", &changed)
           == REAPER_DIPTERA_OK);
    assert(changed == 1);
    assert(reaper_diptera_saccade_transition("", "dns", &changed)
           == REAPER_DIPTERA_INVALID_ARGUMENT);
}

static void test_tarsator(void) {
    const char source[] = {
        'f', 'i', 'r', 's', 't', ' ', ' ', '\r', '\n',
        's', 'e', 'c', 'o', 'n', 'd', 1, ' ', '\t', '\r'
    };
    const char expected[] = "first\nsecond\n";
    char output[32] = {0};
    size_t output_bytes = 0U;
    assert(reaper_diptera_tarsate(
        source, sizeof source, output, sizeof output, &output_bytes)
        == REAPER_DIPTERA_OK);
    assert(output_bytes == sizeof expected - 1U);
    assert(memcmp(output, expected, sizeof expected) == 0);

    char small[2] = {'X', 'Y'};
    output_bytes = 77U;
    assert(reaper_diptera_tarsate(
        "long", 4U, small, sizeof small, &output_bytes)
        == REAPER_DIPTERA_CAPACITY);
    assert(output_bytes == 0U && small[0] == 'X' && small[1] == 'Y');
    assert(reaper_diptera_tarsate(
        NULL, 0U, output, sizeof output, &output_bytes)
        == REAPER_DIPTERA_INVALID_ARGUMENT);
}

int main(void) {
    test_facet_and_pool_plans();
    test_retry_delay();
    test_scope_drift();
    test_saccade_transition();
    test_tarsator();
    return 0;
}
