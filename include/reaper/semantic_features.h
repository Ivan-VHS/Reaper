#ifndef REAPER_SEMANTIC_FEATURES_H
#define REAPER_SEMANTIC_FEATURES_H

#include <stddef.h>
#include <stdint.h>

#define REAPER_SEMANTIC_BPS_MAX UINT16_C(10000)
#define REAPER_SEMANTIC_MAX_DIMENSIONS 16U

typedef enum {
    REAPER_SEMANTIC_OK = 0,
    REAPER_SEMANTIC_INVALID_ARGUMENT,
    REAPER_SEMANTIC_OUT_OF_RANGE,
    REAPER_SEMANTIC_EMPTY_WEIGHT_SET
} ReaperSemanticStatus;

const char *reaper_semantic_status_name(ReaperSemanticStatus status);

/* Weighted pain score: impact 50%, recurrence 30%, repair cost 20%. */
ReaperSemanticStatus reaper_semantic_pain_score(
    uint16_t impact_bps,
    uint16_t recurrence_bps,
    uint16_t repair_cost_bps,
    uint16_t *score_bps
);

/* Evidence-adjusted hypothesis confidence; this never asserts factual truth. */
ReaperSemanticStatus reaper_semantic_concept_confidence(
    uint16_t support_bps,
    uint16_t contradiction_bps,
    uint32_t evidence_count,
    uint32_t minimum_evidence,
    uint16_t admission_threshold_bps,
    uint16_t *confidence_bps,
    uint8_t *admitted
);

/* Deterministic weighted mean for explicit taste/preference dimensions. */
ReaperSemanticStatus reaper_semantic_taste_score(
    const uint16_t *scores_bps,
    const uint16_t *weights_bps,
    size_t count,
    uint16_t *score_bps
);

/*
 * Conservative price stress test. Money is expressed in the smallest currency
 * unit. Amounts are limited to 1,000,000,000,000 to keep all products bounded.
 */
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
);

#endif
