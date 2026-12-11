#include "reaper/semantic_features.h"

#define BPS_SCALE UINT64_C(10000)
#define PRICE_INPUT_LIMIT UINT64_C(1000000000000)

const char *reaper_semantic_status_name(ReaperSemanticStatus status) {
    switch (status) {
        case REAPER_SEMANTIC_OK: return "ok";
        case REAPER_SEMANTIC_INVALID_ARGUMENT: return "invalid argument";
        case REAPER_SEMANTIC_OUT_OF_RANGE: return "out of range";
        case REAPER_SEMANTIC_EMPTY_WEIGHT_SET: return "empty weight set";
    }
    return "unknown semantic status";
}

static int valid_bps(uint16_t value) {
    return value <= REAPER_SEMANTIC_BPS_MAX;
}

ReaperSemanticStatus reaper_semantic_pain_score(
    uint16_t impact_bps,
    uint16_t recurrence_bps,
    uint16_t repair_cost_bps,
    uint16_t *score_bps
) {
    if (score_bps == NULL) return REAPER_SEMANTIC_INVALID_ARGUMENT;
    if (!valid_bps(impact_bps) || !valid_bps(recurrence_bps) ||
        !valid_bps(repair_cost_bps)) {
        return REAPER_SEMANTIC_OUT_OF_RANGE;
    }

    const uint32_t weighted =
        (uint32_t)impact_bps * 50U +
        (uint32_t)recurrence_bps * 30U +
        (uint32_t)repair_cost_bps * 20U;
    const uint16_t result = (uint16_t)((weighted + 50U) / 100U);
    *score_bps = result;
    return REAPER_SEMANTIC_OK;
}

ReaperSemanticStatus reaper_semantic_concept_confidence(
    uint16_t support_bps,
    uint16_t contradiction_bps,
    uint32_t evidence_count,
    uint32_t minimum_evidence,
    uint16_t admission_threshold_bps,
    uint16_t *confidence_bps,
    uint8_t *admitted
) {
    if (confidence_bps == NULL || admitted == NULL || minimum_evidence == 0U) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }
    if (!valid_bps(support_bps) || !valid_bps(contradiction_bps) ||
        !valid_bps(admission_threshold_bps)) {
        return REAPER_SEMANTIC_OUT_OF_RANGE;
    }

    const uint64_t supported =
        ((uint64_t)support_bps * (BPS_SCALE - contradiction_bps) + 5000U) /
        BPS_SCALE;
    const uint32_t usable_evidence = evidence_count < minimum_evidence
        ? evidence_count : minimum_evidence;
    const uint64_t adjusted =
        (supported * usable_evidence) / minimum_evidence;
    const uint16_t result = (uint16_t)adjusted;
    const uint8_t accepted = (uint8_t)(
        evidence_count >= minimum_evidence && result >= admission_threshold_bps
    );

    *confidence_bps = result;
    *admitted = accepted;
    return REAPER_SEMANTIC_OK;
}

ReaperSemanticStatus reaper_semantic_taste_score(
    const uint16_t *scores_bps,
    const uint16_t *weights_bps,
    size_t count,
    uint16_t *score_bps
) {
    if (scores_bps == NULL || weights_bps == NULL || score_bps == NULL ||
        count == 0U || count > REAPER_SEMANTIC_MAX_DIMENSIONS) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }

    uint64_t weighted_sum = 0U;
    uint64_t total_weight = 0U;
    for (size_t index = 0U; index < count; ++index) {
        if (!valid_bps(scores_bps[index]) || !valid_bps(weights_bps[index])) {
            return REAPER_SEMANTIC_OUT_OF_RANGE;
        }
        weighted_sum += (uint64_t)scores_bps[index] * weights_bps[index];
        total_weight += weights_bps[index];
    }
    if (total_weight == 0U) return REAPER_SEMANTIC_EMPTY_WEIGHT_SET;

    const uint16_t result = (uint16_t)(
        (weighted_sum + total_weight / 2U) / total_weight
    );
    *score_bps = result;
    return REAPER_SEMANTIC_OK;
}

ReaperSemanticStatus reaper_semantic_price_durability(
    uint64_t price_minor,
    uint64_t unit_cost_minor,
    uint16_t discount_bps,
    uint16_t cost_shock_bps,
    uint16_t minimum_margin_bps,
    int32_t *stressed_margin_bps,
    uint16_t *durability_bps,
    uint8_t *resilient,
    uint64_t *net_price_minor,
    uint64_t *stressed_cost_minor
) {
    if (stressed_margin_bps == NULL || durability_bps == NULL ||
        resilient == NULL || net_price_minor == NULL || stressed_cost_minor == NULL ||
        price_minor == 0U || unit_cost_minor == 0U) {
        return REAPER_SEMANTIC_INVALID_ARGUMENT;
    }
    if (price_minor > PRICE_INPUT_LIMIT || unit_cost_minor > PRICE_INPUT_LIMIT ||
        discount_bps >= REAPER_SEMANTIC_BPS_MAX ||
        cost_shock_bps > REAPER_SEMANTIC_BPS_MAX ||
        minimum_margin_bps >= REAPER_SEMANTIC_BPS_MAX) {
        return REAPER_SEMANTIC_OUT_OF_RANGE;
    }

    const uint64_t price_factor = BPS_SCALE - discount_bps;
    const uint64_t cost_factor = BPS_SCALE + cost_shock_bps;
    const uint64_t net_price = (price_minor * price_factor) / BPS_SCALE;
    const uint64_t stressed_product = unit_cost_minor * cost_factor;
    const uint64_t stressed_cost = stressed_product / BPS_SCALE +
        (stressed_product % BPS_SCALE == 0U ? 0U : 1U);
    if (net_price == 0U) return REAPER_SEMANTIC_OUT_OF_RANGE;

    int32_t margin = 0;
    if (stressed_cost >= net_price) {
        const uint64_t excess = stressed_cost - net_price;
        margin = excess >= net_price
            ? -10000
            : -(int32_t)((excess * BPS_SCALE) / net_price);
    } else {
        margin = (int32_t)(((net_price - stressed_cost) * BPS_SCALE) / net_price);
    }

    const uint8_t can_withstand = (uint8_t)(margin >= (int32_t)minimum_margin_bps);
    uint16_t durability = 0U;
    if (can_withstand != 0U) {
        const uint32_t headroom = (uint32_t)(margin - (int32_t)minimum_margin_bps);
        const uint32_t available = 10000U - minimum_margin_bps;
        durability = (uint16_t)((headroom * 10000U) / available);
    }

    *stressed_margin_bps = margin;
    *durability_bps = durability;
    *resilient = can_withstand;
    *net_price_minor = net_price;
    *stressed_cost_minor = stressed_cost;
    return REAPER_SEMANTIC_OK;
}
