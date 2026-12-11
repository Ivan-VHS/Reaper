#include "reaper/semantic_features.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_status_names(void) {
    assert(strcmp(reaper_semantic_status_name(REAPER_SEMANTIC_OK), "ok") == 0);
    assert(strcmp(reaper_semantic_status_name(REAPER_SEMANTIC_EMPTY_WEIGHT_SET),
                  "empty weight set") == 0);
    assert(strcmp(reaper_semantic_status_name(REAPER_SEMANTIC_CAPACITY),
                  "capacity exceeded") == 0);
    assert(strcmp(reaper_semantic_status_name((ReaperSemanticStatus)99),
                  "unknown semantic status") == 0);
}

static void test_native_window_contract(void) {
    ReaperSemanticWindowSpec spec = {
        "mora.main", "Mora", 1440U, 900U, 960U, 640U, 1U
    };
    ReaperSemanticWindowState state = {0}, next = {0};
    assert(reaper_semantic_window_create(&spec, &state) == REAPER_SEMANTIC_OK);
    assert(state.state == REAPER_SEMANTIC_WINDOW_CREATED && state.generation == 0U);
    assert(reaper_semantic_window_transition(&state, REAPER_SEMANTIC_WINDOW_SHOW, 0U, 0U, &next) == REAPER_SEMANTIC_OK);
    assert(next.state == REAPER_SEMANTIC_WINDOW_VISIBLE && next.generation == 1U);
    assert(reaper_semantic_window_transition(&next, REAPER_SEMANTIC_WINDOW_RESIZE, 1280U, 720U, &state) == REAPER_SEMANTIC_OK);
    assert(state.width == 1280U && state.height == 720U && state.generation == 2U);
    assert(reaper_semantic_window_transition(&state, REAPER_SEMANTIC_WINDOW_HIDE, 0U, 0U, &next) == REAPER_SEMANTIC_OK);
    assert(next.state == REAPER_SEMANTIC_WINDOW_HIDDEN);
    assert(reaper_semantic_window_transition(&next, REAPER_SEMANTIC_WINDOW_CLOSE, 0U, 0U, &state) == REAPER_SEMANTIC_OK);
    assert(state.state == REAPER_SEMANTIC_WINDOW_CLOSED);
    assert(reaper_semantic_window_transition(&state, REAPER_SEMANTIC_WINDOW_CLOSE, 0U, 0U, &next) == REAPER_SEMANTIC_INVALID_STATE);
    spec.has_create_capability = 0U;
    assert(reaper_semantic_window_create(&spec, &next) == REAPER_SEMANTIC_PERMISSION_DENIED);
    spec.has_create_capability = 1U;
    spec.width = 500U;
    assert(reaper_semantic_window_create(&spec, &next) == REAPER_SEMANTIC_OUT_OF_RANGE);
}

static void test_service_lifecycle_contract(void) {
    ReaperSemanticServiceSpec spec = { "indexer", "1.0", 1U };
    ReaperSemanticServiceState state = {0}, next = {0};
    assert(reaper_semantic_service_create(&spec, &state) == REAPER_SEMANTIC_OK);
    assert(state.state == REAPER_SEMANTIC_SERVICE_STOPPED);
    assert(reaper_semantic_service_transition(&state, REAPER_SEMANTIC_SERVICE_START, &next) == REAPER_SEMANTIC_OK);
    assert(next.state == REAPER_SEMANTIC_SERVICE_STARTING);
    assert(reaper_semantic_service_transition(&next, REAPER_SEMANTIC_SERVICE_READY, &state) == REAPER_SEMANTIC_OK);
    assert(state.state == REAPER_SEMANTIC_SERVICE_RUNNING);
    assert(reaper_semantic_service_transition(&state, REAPER_SEMANTIC_SERVICE_STOP, &next) == REAPER_SEMANTIC_OK);
    assert(next.state == REAPER_SEMANTIC_SERVICE_STOPPING);
    assert(reaper_semantic_service_transition(&next, REAPER_SEMANTIC_SERVICE_STOPPED_EVENT, &state) == REAPER_SEMANTIC_OK);
    assert(state.state == REAPER_SEMANTIC_SERVICE_STOPPED);
    assert(reaper_semantic_service_transition(&state, REAPER_SEMANTIC_SERVICE_READY, &next) == REAPER_SEMANTIC_INVALID_STATE);
    spec.has_manager_capability = 0U;
    assert(reaper_semantic_service_create(&spec, &next) == REAPER_SEMANTIC_PERMISSION_DENIED);
}

static void test_pain_score(void) {
    uint16_t score = 777U;
    assert(reaper_semantic_pain_score(10000U, 5000U, 0U, &score) == REAPER_SEMANTIC_OK);
    assert(score == 6500U);
    assert(reaper_semantic_pain_score(1U, 0U, 0U, &score) == REAPER_SEMANTIC_OK);
    assert(score == 1U);
    assert(reaper_semantic_pain_score(10001U, 0U, 0U, &score) == REAPER_SEMANTIC_OUT_OF_RANGE);
    assert(score == 1U);
    assert(reaper_semantic_pain_score(1U, 2U, 3U, NULL) == REAPER_SEMANTIC_INVALID_ARGUMENT);
}

static void test_typed_zero(void) {
    ReaperSemanticZero value = {{0}, 999};
    assert(reaper_semantic_zero_make("number", &value) == REAPER_SEMANTIC_OK);
    assert(value.integer_value == 0);
    assert(reaper_semantic_zero_matches(&value, "number") == 1U);
    assert(reaper_semantic_zero_matches(&value, "text") == 0U);
    assert(reaper_semantic_zero_make("", &value) == REAPER_SEMANTIC_INVALID_ARGUMENT);
    assert(reaper_semantic_zero_matches(NULL, "number") == 0U);
}

static void test_concept_confidence(void) {
    uint16_t confidence = 0U;
    uint8_t admitted = 0U;
    assert(reaper_semantic_concept_confidence(9000U, 2000U, 5U, 5U, 7000U, &confidence, &admitted) == REAPER_SEMANTIC_OK);
    assert(confidence == 7200U && admitted == 1U);
    assert(reaper_semantic_concept_confidence(9000U, 2000U, 2U, 5U, 7000U, &confidence, &admitted) == REAPER_SEMANTIC_OK);
    assert(confidence == 2880U && admitted == 0U);
    assert(reaper_semantic_concept_confidence(9000U, 10000U, 5U, 5U, 0U, &confidence, &admitted) == REAPER_SEMANTIC_OK);
    assert(confidence == 0U && admitted == 1U);
    assert(reaper_semantic_concept_confidence(1U, 1U, 1U, 0U, 1U, &confidence, &admitted) == REAPER_SEMANTIC_INVALID_ARGUMENT);
}

static void test_predicates(void) {
    uint8_t result = 9U;
    assert(reaper_semantic_predicate_i64(7, REAPER_SEMANTIC_PREDICATE_GTE, 7, &result) == REAPER_SEMANTIC_OK);
    assert(result == 1U);
    assert(reaper_semantic_predicate_i64(-2, REAPER_SEMANTIC_PREDICATE_LT, 0, &result) == REAPER_SEMANTIC_OK);
    assert(result == 1U);
    assert(reaper_semantic_predicate_i64(1, (ReaperSemanticPredicateOperator)99, 0, &result) == REAPER_SEMANTIC_INVALID_ARGUMENT);
    assert(result == 1U);
}

static void test_stable_deduplication(void) {
    const int64_t input[] = { 3, 1, 3, 2, 1 };
    int64_t output[5] = { 99, 99, 99, 99, 99 };
    size_t count = 0U;
    assert(reaper_semantic_deduplicate_i64(input, 5U, output, 5U, &count) == REAPER_SEMANTIC_OK);
    assert(count == 3U && output[0] == 3 && output[1] == 1 && output[2] == 2);
    assert(output[3] == 99);
    assert(reaper_semantic_deduplicate_i64(input, 5U, output, 2U, &count) == REAPER_SEMANTIC_CAPACITY);
    assert(count == 3U && output[0] == 3);
    assert(reaper_semantic_deduplicate_i64(NULL, 1U, output, 5U, &count) == REAPER_SEMANTIC_INVALID_ARGUMENT);
    int64_t too_many[REAPER_SEMANTIC_MAX_DUPLICATES_INPUT + 1U] = {0};
    assert(reaper_semantic_deduplicate_i64(too_many, REAPER_SEMANTIC_MAX_DUPLICATES_INPUT + 1U, output, 5U, &count) == REAPER_SEMANTIC_OUT_OF_RANGE);
}

static void test_suslik_cache(void) {
    ReaperSemanticSuslikCache cache;
    uint64_t value_handle = 0U;
    size_t removed = 0U;
    reaper_semantic_suslik_init(&cache);
    assert(cache.count == 0U);
    assert(reaper_semantic_suslik_offer(&cache, "query:alpha", 41U, 3U, 20U) == REAPER_SEMANTIC_OK);
    assert(reaper_semantic_suslik_offer(&cache, "query:alpha", 42U, 3U, 24U) == REAPER_SEMANTIC_OK);
    assert(cache.count == 1U);
    assert(reaper_semantic_suslik_take(&cache, "query:alpha", 3U, 23U, &value_handle) == REAPER_SEMANTIC_OK);
    assert(value_handle == 42U);
    assert(reaper_semantic_suslik_take(&cache, "query:alpha", 4U, 23U, &value_handle) == REAPER_SEMANTIC_NOT_FOUND);
    assert(reaper_semantic_suslik_take(&cache, "query:alpha", 3U, 24U, &value_handle) == REAPER_SEMANTIC_NOT_FOUND);
    assert(reaper_semantic_suslik_offer(&cache, "old-generation", 8U, 2U, 50U) == REAPER_SEMANTIC_OK);
    assert(reaper_semantic_suslik_prune(&cache, 3U, 24U, &removed) == REAPER_SEMANTIC_OK);
    assert(removed == 2U && cache.count == 0U);
    for (uint32_t index = 0U; index < REAPER_SEMANTIC_SUSLIK_CAPACITY; ++index) {
        char key[32];
        (void)snprintf(key, sizeof key, "key-%u", (unsigned int)index);
        assert(reaper_semantic_suslik_offer(&cache, key, index, 1U, 100U) == REAPER_SEMANTIC_OK);
    }
    assert(cache.count == REAPER_SEMANTIC_SUSLIK_CAPACITY);
    assert(reaper_semantic_suslik_offer(&cache, "overflow", 1U, 1U, 100U) == REAPER_SEMANTIC_CAPACITY);
}

static void test_persona_grooming(void) {
    const uint16_t base[] = { 3000U, 5000U, 8000U, 2000U, 4000U };
    const uint16_t preferences[] = { 9000U, 7000U, 2000U, 8000U, 10000U };
    uint16_t output[REAPER_SEMANTIC_PROFILE_DIMENSIONS] = {0};
    assert(reaper_semantic_persona_groom(base, preferences, 5000U, output) == REAPER_SEMANTIC_OK);
    assert(output[0] == 6000U && output[1] == 6000U && output[2] == 5000U);
    assert(output[3] == 5000U && output[4] == 7000U);
    const uint16_t invalid[] = { 10001U, 0U, 0U, 0U, 0U };
    assert(reaper_semantic_persona_groom(base, invalid, 5000U, output) == REAPER_SEMANTIC_OUT_OF_RANGE);
}

static void test_taste_score(void) {
    const uint16_t scores[] = { 10000U, 5000U };
    const uint16_t weights[] = { 1U, 3U };
    uint16_t score = 0U;
    assert(reaper_semantic_taste_score(scores, weights, 2U, &score) == REAPER_SEMANTIC_OK);
    assert(score == 6250U);
    const uint16_t zero_weights[] = { 0U, 0U };
    assert(reaper_semantic_taste_score(scores, zero_weights, 2U, &score) == REAPER_SEMANTIC_EMPTY_WEIGHT_SET);
    const uint16_t invalid_score[] = { 10001U };
    const uint16_t one_weight[] = { 1U };
    assert(reaper_semantic_taste_score(invalid_score, one_weight, 1U, &score) == REAPER_SEMANTIC_OUT_OF_RANGE);
    assert(reaper_semantic_taste_score(scores, weights, 17U, &score) == REAPER_SEMANTIC_INVALID_ARGUMENT);
    assert(reaper_semantic_taste_score(NULL, weights, 2U, &score) == REAPER_SEMANTIC_INVALID_ARGUMENT);
}

static void test_price_durability(void) {
    int32_t margin = 0;
    uint16_t durability = 0U;
    uint8_t resilient = 0U;
    uint64_t net_price = 0U;
    uint64_t stressed_cost = 0U;
    assert(reaper_semantic_price_durability(10000U, 6000U, 0U, 0U, 2500U, &margin, &durability, &resilient, &net_price, &stressed_cost) == REAPER_SEMANTIC_OK);
    assert(margin == 4000 && durability == 2000U && resilient == 1U);
    assert(net_price == 10000U && stressed_cost == 6000U);
    assert(reaper_semantic_price_durability(10000U, 6000U, 0U, 1U, 2500U, &margin, &durability, &resilient, &net_price, &stressed_cost) == REAPER_SEMANTIC_OK);
    assert(stressed_cost == 6001U);
    assert(reaper_semantic_price_durability(10000U, 6000U, 5000U, 10000U, 2500U, &margin, &durability, &resilient, &net_price, &stressed_cost) == REAPER_SEMANTIC_OK);
    assert(margin == -10000 && durability == 0U && resilient == 0U);
    assert(net_price == 5000U && stressed_cost == 12000U);
    assert(reaper_semantic_price_durability(1U, 1U, 9999U, 0U, 1000U, &margin, &durability, &resilient, &net_price, &stressed_cost) == REAPER_SEMANTIC_OUT_OF_RANGE);
    assert(reaper_semantic_price_durability(UINT64_MAX, 1U, 0U, 0U, 1000U, &margin, &durability, &resilient, &net_price, &stressed_cost) == REAPER_SEMANTIC_OUT_OF_RANGE);
    assert(reaper_semantic_price_durability(10U, 5U, 10000U, 0U, 1000U, &margin, &durability, &resilient, &net_price, &stressed_cost) == REAPER_SEMANTIC_OUT_OF_RANGE);
    assert(reaper_semantic_price_durability(10U, 5U, 0U, 0U, 1000U, NULL, &durability, &resilient, &net_price, &stressed_cost) == REAPER_SEMANTIC_INVALID_ARGUMENT);
}

int main(void) {
    test_status_names();
    test_native_window_contract();
    test_service_lifecycle_contract();
    test_pain_score();
    test_typed_zero();
    test_concept_confidence();
    test_predicates();
    test_stable_deduplication();
    test_suslik_cache();
    test_persona_grooming();
    test_taste_score();
    test_price_durability();
    puts("semantic features: all checks passed");
    return 0;
}
