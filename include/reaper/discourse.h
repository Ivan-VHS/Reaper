#ifndef REAPER_DISCOURSE_H
#define REAPER_DISCOURSE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_DISCOURSE_ABI_VERSION 1u
#define REAPER_DISCOURSE_MAX_FACETS 64u
#define REAPER_DISCOURSE_MAX_AMENDMENTS 32u
#define REAPER_DISCOURSE_MAX_PREAMBLE 16u
#define REAPER_DISCOURSE_MAX_TOPICS 64u
#define REAPER_DISCOURSE_MAX_LANDING_STEPS 64u

typedef enum {
    REAPER_DISCOURSE_OPERATOR_FACETATOR = 1,
    REAPER_DISCOURSE_OPERATOR_VETOGRAPH,
    REAPER_DISCOURSE_OPERATOR_AMENDMENT_WALK,
    REAPER_DISCOURSE_OPERATOR_PREAMBULATOR,
    REAPER_DISCOURSE_OPERATOR_JURISDICTIONER,
    REAPER_DISCOURSE_OPERATOR_SUBLANDING,
    REAPER_DISCOURSE_OPERATOR_HUM_REGULATOR
} ReaperDiscourseOperatorId;

typedef struct {
    ReaperDiscourseOperatorId id;
    const char *name;
    const char *speech_operation;
    const char *semantic_contract;
} ReaperDiscourseOperator;

typedef enum {
    REAPER_DISCOURSE_ROUTE_NORMAL = 0,
    REAPER_DISCOURSE_ROUTE_PRELIMINARY,
    REAPER_DISCOURSE_ROUTE_SUSPENSIVE,
    REAPER_DISCOURSE_ROUTE_DEFLECT
} ReaperDiscourseRouteMode;

typedef enum {
    REAPER_DISCOURSE_STATE_ALLOWED = 0,
    REAPER_DISCOURSE_STATE_VETOED,
    REAPER_DISCOURSE_STATE_DEFERRED,
    REAPER_DISCOURSE_STATE_DEFLECTED
} ReaperDiscourseRouteState;

typedef enum {
    REAPER_DISCOURSE_HUM_OFF = 0,
    REAPER_DISCOURSE_HUM_STEADY,
    REAPER_DISCOURSE_HUM_MODULATED
} ReaperDiscourseHumMode;

typedef enum {
    REAPER_DISCOURSE_OK = 0,
    REAPER_DISCOURSE_INVALID_ARGUMENT,
    REAPER_DISCOURSE_UNSUPPORTED_VERSION,
    REAPER_DISCOURSE_INVALID_IDENTITY,
    REAPER_DISCOURSE_INVALID_TEXT,
    REAPER_DISCOURSE_RESOURCE_LIMIT,
    REAPER_DISCOURSE_INVALID_ROUTE,
    REAPER_DISCOURSE_INVALID_LANDING,
    REAPER_DISCOURSE_INVALID_HUM,
    REAPER_DISCOURSE_INVALID_JURISDICTION
} ReaperDiscourseStatus;

/*
 * Borrowed, length-delimited view of the Reaper DISCOURSE_V1 record.
 * All lengths are UTF-8 byte counts, excluding a trailing NUL when present.
 * No field is retained and no allocation is performed by the validator.
 */
typedef struct {
    uint32_t abi_version;

    const char *message_id;
    size_t message_id_bytes;
    const char *core;
    size_t core_bytes;
    const char *body;
    size_t body_bytes;

    size_t facet_count;
    size_t amendment_count;
    size_t preamble_count;

    ReaperDiscourseRouteMode route_mode;
    ReaperDiscourseRouteState route_state;
    /* Required for preliminary, suspensive and deflect modes; optional for normal. */
    const char *route_reason;
    size_t route_reason_bytes;
    const char *alternate_route;
    size_t alternate_route_bytes;

    const char *jurisdiction;
    size_t jurisdiction_bytes;
    /* Zero is valid only for the default "general" jurisdiction. */
    size_t allowed_topic_count;

    const char *landing_target;
    size_t landing_target_bytes;
    const char *landing_observation;
    size_t landing_observation_bytes;
    size_t landing_steps_remaining;

    ReaperDiscourseHumMode hum_mode;
    unsigned hum_density;
    unsigned hum_cadence;
} ReaperDiscourseEnvelope;

typedef struct {
    ReaperDiscourseStatus status;
    const char *field;
    const char *message;
} ReaperDiscourseError;

/* Stable, read-only metadata for the seven source-level discourse operators. */
size_t reaper_discourse_operator_count(void);
const ReaperDiscourseOperator *reaper_discourse_operator_at(size_t index);
const ReaperDiscourseOperator *reaper_discourse_operator_find(const char *name);

/*
 * Validate native-boundary invariants for a Reaper DISCOURSE_V1 envelope.
 * Returns REAPER_DISCOURSE_OK on success and fills error on failure.
 * The function is deterministic, allocation-free and safe for read-only use.
 */
ReaperDiscourseStatus reaper_discourse_validate(
    const ReaperDiscourseEnvelope *envelope,
    ReaperDiscourseError *error
);

#ifdef __cplusplus
}
#endif

#endif
