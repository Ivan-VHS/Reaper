#include "reaper/semantic_features.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void test_status_names(void) {
    assert(strcmp(reaper_semantic_status_name(REAPER_SEMANTIC_OK), "ok") == 0);
    assert(strcmp(reaper_semantic_status_name(REAPER_SEMANTIC_EMPTY_WEIGHT_SET),
                  "empty weight set") == 0);
    assert(strcmp(reaper_semantic_status_name((ReaperSemanticStatus)99),
                  "unknown semantic status") == 0);
}

static void test_pain_score(void) {
    uint16_t score = 777U;
    assert(reaper_semantic_pain_score(10000U, 5000U, 0U, &score) == REAPER_SEMANTIC_OK);
    assert(score == 6500U);
    assert(reaper_semantic_pain_score(10001U, 0U, 0U, &score) == REAPER_SEMANTIC_OUT_OF_RANGE);
    assert(score == 6500U);
    assert(reaper_semantic_pain_score(1U, 2U, 3U, NULL) == REAPER_SEMANTIC_INVALID_ARGUMENT);
}

static void test_concept_confidence(void) {
    uint16_t confidence = 0U;
    uint8_t admitted = 0U;
    assert(reaper_semantic_concept_confidence(9000U, 2000U, 5U, 5U, 7000U,
        &confidence, &admitted) == REAPER_SEMANTIC_OK);
    assert(confidence == 7200U && admitted == 1U);
    assert(reaper_semantic_concept_confidence(9000U, 2000U, 2U, 5U, 7000U,
        &confidence, &admitted) == REAPER_SEMANTIC_OK);
    assert(confidence == 2880U && admitted == 0U);
    assert(reaper_semantic_concept_confidence(9000U, 10000U, 5U, 5U, 0U,
        &confidence, &admitted) == REAPER_SEMANTIC_OK);
    assert(confidence == 0U && admitted == 1U);
    assert(reaper_semantic_concept_confidence(1U, 1U, 1U, 0U, 1U,
        &confidence, &admitted) == REAPER_SEMANTIC_INVALID_ARGUMENT);
}

static void test_taste_score(void) {
    const uint16_t scores[] = { 10000U, 5000U };
    const uint16_t weights[] = { 1U, 3U };
    uint16_t score = 0U;
    assert(reaper_semantic_taste_score(scores, weights, 2U, &score) == REAPER_SEMANTIC_OK);
    assert(score == 6250U);
    const uint16_t zero_weights[] = { 0U, 0U };
    assert(reaper_semantic_taste_score(scores, zero_weights, 2U, &score)
           == REAPER_SEMANTIC_EMPTY_WEIGHT_SET);
    const uint16_t invalid_score[] = { 10001U };
    const uint16_t one_weight[] = { 1U };
    assert(reaper_semantic_taste_score(invalid_score, one_weight, 1U, &score)
           == REAPER_SEMANTIC_OUT_OF_RANGE);
    assert(reaper_semantic_taste_score(scores, weights, 17U, &score)
           == REAPER_SEMANTIC_INVALID_ARGUMENT);
    assert(reaper_semantic_taste_score(NULL, weights, 2U, &score)
           == REAPER_SEMANTIC_INVALID_ARGUMENT);
}

static void test_price_durability(void) {
    int32_t margin = 0;
    uint16_t durability = 0U;
    uint8_t resilient = 0U;
    uint64_t net_price = 0U;
    uint64_t stressed_cost = 0U;
    assert(reaper_semantic_price_durability(10000U, 6000U, 0U, 0U, 2500U,
        &margin, &durability, &resilient, &net_price, &stressed_cost)
        == REAPER_SEMANTIC_OK);
    assert(margin == 4000 && durability == 2000U && resilient == 1U);
    assert(net_price == 10000U && stressed_cost == 6000U);

    assert(reaper_semantic_price_durability(10000U, 6000U, 5000U, 10000U, 2500U,
        &margin, &durability, &resilient, &net_price, &stressed_cost)
        == REAPER_SEMANTIC_OK);
    assert(margin == -10000 && durability == 0U && resilient == 0U);
    assert(net_price == 5000U && stressed_cost == 12000U);

    assert(reaper_semantic_price_durability(1U, 1U, 9999U, 0U, 1000U,
        &margin, &durability, &resilient, &net_price, &stressed_cost)
        == REAPER_SEMANTIC_OUT_OF_RANGE);
    assert(reaper_semantic_price_durability(UINT64_MAX, 1U, 0U, 0U, 1000U,
        &margin, &durability, &resilient, &net_price, &stressed_cost)
        == REAPER_SEMANTIC_OUT_OF_RANGE);
    assert(reaper_semantic_price_durability(10U, 5U, 10000U, 0U, 1000U,
        &margin, &durability, &resilient, &net_price, &stressed_cost)
        == REAPER_SEMANTIC_OUT_OF_RANGE);
    assert(reaper_semantic_price_durability(10U, 5U, 0U, 0U, 1000U,
        NULL, &durability, &resilient, &net_price, &stressed_cost)
        == REAPER_SEMANTIC_INVALID_ARGUMENT);
}

int main(void) {
    test_status_names();
    test_pain_score();
    test_concept_confidence();
    test_taste_score();
    test_price_durability();
    puts("semantic features: all checks passed");
    return 0;
}
