#ifndef REAPER_SEMANTIC_FEATURES_H
#define REAPER_SEMANTIC_FEATURES_H

#include <stddef.h>
#include <stdint.h>

#define REAPER_SEMANTIC_BPS_MAX UINT16_C(10000)
#define REAPER_SEMANTIC_MAX_DIMENSIONS 16U
#define REAPER_SEMANTIC_PROFILE_DIMENSIONS 5U
#define REAPER_SEMANTIC_MAX_DUPLICATES_INPUT 256U
#define REAPER_SEMANTIC_SUSLIK_CAPACITY 64U
#define REAPER_SEMANTIC_SUSLIK_KEY_CAPACITY 96U
#define REAPER_SEMANTIC_ZERO_TYPE_CAPACITY 64U

typedef enum {
    REAPER_SEMANTIC_OK = 0,
    REAPER_SEMANTIC_INVALID_ARGUMENT,
    REAPER_SEMANTIC_OUT_OF_RANGE,
    REAPER_SEMANTIC_EMPTY_WEIGHT_SET,
    REAPER_SEMANTIC_PERMISSION_DENIED,
    REAPER_SEMANTIC_INVALID_STATE,
    REAPER_SEMANTIC_NOT_FOUND,
    REAPER_SEMANTIC_CAPACITY,
    /* Appended to preserve the numeric values of the existing public status ABI. */
    REAPER_SEMANTIC_EVIDENCE_REQUIRED,
    REAPER_SEMANTIC_TARGET_UNSUPPORTED,
    REAPER_SEMANTIC_INVALID_CONTRACT
} ReaperSemanticStatus;

const char *reaper_semantic_status_name(ReaperSemanticStatus status);

/* SNE-02: request validation and lifecycle only; no native window is opened. */
typedef enum {
    REAPER_SEMANTIC_WINDOW_CREATED = 0,
    REAPER_SEMANTIC_WINDOW_VISIBLE,
    REAPER_SEMANTIC_WINDOW_HIDDEN,
    REAPER_SEMANTIC_WINDOW_CLOSED
} ReaperSemanticWindowStateKind;

typedef enum {
    REAPER_SEMANTIC_WINDOW_SHOW = 0,
    REAPER_SEMANTIC_WINDOW_HIDE,
    REAPER_SEMANTIC_WINDOW_RESIZE,
    REAPER_SEMANTIC_WINDOW_CLOSE
} ReaperSemanticWindowEvent;

typedef struct {
    const char *identifier;
    const char *title;
    uint32_t width;
    uint32_t height;
    uint32_t minimum_width;
    uint32_t minimum_height;
    uint8_t has_create_capability;
} ReaperSemanticWindowSpec;

typedef struct {
    uint32_t generation;
    ReaperSemanticWindowStateKind state;
    uint32_t width;
    uint32_t height;
    uint32_t minimum_width;
    uint32_t minimum_height;
} ReaperSemanticWindowState;

ReaperSemanticStatus reaper_semantic_window_create(
    const ReaperSemanticWindowSpec *spec,
    ReaperSemanticWindowState *state
);
ReaperSemanticStatus reaper_semantic_window_transition(
    const ReaperSemanticWindowState *current,
    ReaperSemanticWindowEvent event,
    uint32_t width,
    uint32_t height,
    ReaperSemanticWindowState *next
);

/* SNE-03: declarative service lifecycle; process control belongs to the host. */
typedef enum {
    REAPER_SEMANTIC_SERVICE_STOPPED = 0,
    REAPER_SEMANTIC_SERVICE_STARTING,
    REAPER_SEMANTIC_SERVICE_RUNNING,
    REAPER_SEMANTIC_SERVICE_STOPPING,
    REAPER_SEMANTIC_SERVICE_FAILED
} ReaperSemanticServiceStateKind;

typedef enum {
    REAPER_SEMANTIC_SERVICE_START = 0,
    REAPER_SEMANTIC_SERVICE_READY,
    REAPER_SEMANTIC_SERVICE_STOP,
    REAPER_SEMANTIC_SERVICE_STOPPED_EVENT,
    REAPER_SEMANTIC_SERVICE_FAIL
} ReaperSemanticServiceEvent;

typedef struct {
    const char *name;
    const char *version;
    uint8_t has_manager_capability;
} ReaperSemanticServiceSpec;

typedef struct {
    uint32_t generation;
    ReaperSemanticServiceStateKind state;
} ReaperSemanticServiceState;

ReaperSemanticStatus reaper_semantic_service_create(
    const ReaperSemanticServiceSpec *spec,
    ReaperSemanticServiceState *state
);
ReaperSemanticStatus reaper_semantic_service_transition(
    const ReaperSemanticServiceState *current,
    ReaperSemanticServiceEvent event,
    ReaperSemanticServiceState *next
);

/* SNE-04: weighted prioritisation signal, not a psychological assessment. */
ReaperSemanticStatus reaper_semantic_pain_score(
    uint16_t impact_bps,
    uint16_t recurrence_bps,
    uint16_t repair_cost_bps,
    uint16_t *score_bps
);

/* SNE-05: typed zero is distinct from absence and uninitialised storage. */
typedef struct {
    char type_id[REAPER_SEMANTIC_ZERO_TYPE_CAPACITY];
    int64_t integer_value;
} ReaperSemanticZero;

ReaperSemanticStatus reaper_semantic_zero_make(
    const char *type_id,
    ReaperSemanticZero *zero_value
);
uint8_t reaper_semantic_zero_matches(
    const ReaperSemanticZero *zero_value,
    const char *type_id
);

/* SNE-06: evidence-adjusted hypothesis confidence; never a truth certificate. */
ReaperSemanticStatus reaper_semantic_concept_confidence(
    uint16_t support_bps,
    uint16_t contradiction_bps,
    uint32_t evidence_count,
    uint32_t minimum_evidence,
    uint16_t admission_threshold_bps,
    uint16_t *confidence_bps,
    uint8_t *admitted
);

/* SNE-07: explicit numeric predicates. */
typedef enum {
    REAPER_SEMANTIC_PREDICATE_EQ = 0,
    REAPER_SEMANTIC_PREDICATE_NE,
    REAPER_SEMANTIC_PREDICATE_GT,
    REAPER_SEMANTIC_PREDICATE_GTE,
    REAPER_SEMANTIC_PREDICATE_LT,
    REAPER_SEMANTIC_PREDICATE_LTE
} ReaperSemanticPredicateOperator;

ReaperSemanticStatus reaper_semantic_predicate_i64(
    int64_t left,
    ReaperSemanticPredicateOperator operation,
    int64_t right,
    uint8_t *result
);

/* SNE-08: bounded stable integer deduplication; first occurrence is retained. */
ReaperSemanticStatus reaper_semantic_deduplicate_i64(
    const int64_t *input,
    size_t input_count,
    int64_t *output,
    size_t output_capacity,
    size_t *output_count
);

/* SNE-09: fixed-size result-handle cache; no code execution or heap allocation. */
typedef struct {
    char key[REAPER_SEMANTIC_SUSLIK_KEY_CAPACITY];
    uint64_t value_handle;
    uint64_t expires_at;
    uint32_t generation;
    uint8_t occupied;
} ReaperSemanticSuslikEntry;

typedef struct {
    ReaperSemanticSuslikEntry entries[REAPER_SEMANTIC_SUSLIK_CAPACITY];
    size_t count;
} ReaperSemanticSuslikCache;

void reaper_semantic_suslik_init(ReaperSemanticSuslikCache *cache);
ReaperSemanticStatus reaper_semantic_suslik_offer(
    ReaperSemanticSuslikCache *cache,
    const char *key,
    uint64_t value_handle,
    uint32_t generation,
    uint64_t expires_at
);
ReaperSemanticStatus reaper_semantic_suslik_take(
    const ReaperSemanticSuslikCache *cache,
    const char *key,
    uint32_t generation,
    uint64_t now,
    uint64_t *value_handle
);
ReaperSemanticStatus reaper_semantic_suslik_prune(
    ReaperSemanticSuslikCache *cache,
    uint32_t generation,
    uint64_t now,
    size_t *removed_count
);

/* SNE-10: five explicit presentation dimensions; no trait inference. */
ReaperSemanticStatus reaper_semantic_persona_groom(
    const uint16_t base_profile[REAPER_SEMANTIC_PROFILE_DIMENSIONS],
    const uint16_t explicit_preferences[REAPER_SEMANTIC_PROFILE_DIMENSIONS],
    uint16_t blend_bps,
    uint16_t output[REAPER_SEMANTIC_PROFILE_DIMENSIONS]
);

/* SNE-11: deterministic weighted mean of explicit preference scores. */
ReaperSemanticStatus reaper_semantic_taste_score(
    const uint16_t *scores_bps,
    const uint16_t *weights_bps,
    size_t count,
    uint16_t *score_bps
);

/* SNE-12: conservative fixed-point price/cost stress test. */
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
