#include "reaper/discourse.h"

#include <string.h>

static const ReaperDiscourseOperator OPERATORS[] = {
    {
        REAPER_DISCOURSE_OPERATOR_FACETATOR,
        "facetator",
        "facetator",
        "Split one statement into bounded, independently identified views."
    },
    {
        REAPER_DISCOURSE_OPERATOR_VETOGRAPH,
        "vetograph",
        "vetograph",
        "Apply an explicit allow, preliminary veto, suspension or deflection."
    },
    {
        REAPER_DISCOURSE_OPERATOR_AMENDMENT_WALK,
        "amendment_walk",
        "amendment_walk",
        "Apply ordered revisions while retaining the immutable original core."
    },
    {
        REAPER_DISCOURSE_OPERATOR_PREAMBULATOR,
        "preambulator",
        "preambulator",
        "Keep general principles separate from the concrete statement."
    },
    {
        REAPER_DISCOURSE_OPERATOR_JURISDICTIONER,
        "jurisdictioner",
        "jurisdictioner",
        "Declare a domain and a bounded set of applicable topics."
    },
    {
        REAPER_DISCOURSE_OPERATOR_SUBLANDING,
        "sublanding",
        "sublanding",
        "Hold a local focus for a finite number of logical steps."
    },
    {
        REAPER_DISCOURSE_OPERATOR_HUM_REGULATOR,
        "hum_regulator",
        "hum_regulator",
        "Describe abstract background cadence without producing audio."
    }
};

static int required_text_valid(const char *value, size_t length, size_t maximum) {
    if (value == NULL || length == 0u || length > maximum) {
        return 0;
    }
    return memchr(value, '\0', length) == NULL;
}

static int optional_text_valid(const char *value, size_t length, size_t maximum) {
    if (length == 0u) {
        return 1;
    }
    return required_text_valid(value, length, maximum);
}

static ReaperDiscourseStatus fail(
    ReaperDiscourseError *error,
    ReaperDiscourseStatus status,
    const char *field,
    const char *message
) {
    if (error != NULL) {
        error->status = status;
        error->field = field;
        error->message = message;
    }
    return status;
}

size_t reaper_discourse_operator_count(void) {
    return sizeof OPERATORS / sizeof OPERATORS[0];
}

const ReaperDiscourseOperator *reaper_discourse_operator_at(size_t index) {
    if (index >= reaper_discourse_operator_count()) {
        return NULL;
    }
    return &OPERATORS[index];
}

const ReaperDiscourseOperator *reaper_discourse_operator_find(const char *name) {
    size_t index;

    if (name == NULL || name[0] == '\0') {
        return NULL;
    }

    for (index = 0u; index < reaper_discourse_operator_count(); ++index) {
        if (strcmp(name, OPERATORS[index].name) == 0) {
            return &OPERATORS[index];
        }
    }
    return NULL;
}

static int route_is_consistent(const ReaperDiscourseEnvelope *value) {
    switch (value->route_mode) {
        case REAPER_DISCOURSE_ROUTE_NORMAL:
            return value->route_state == REAPER_DISCOURSE_STATE_ALLOWED &&
                   value->alternate_route_bytes == 0u;
        case REAPER_DISCOURSE_ROUTE_PRELIMINARY:
            return (value->route_state == REAPER_DISCOURSE_STATE_ALLOWED ||
                    value->route_state == REAPER_DISCOURSE_STATE_VETOED) &&
                   value->alternate_route_bytes == 0u;
        case REAPER_DISCOURSE_ROUTE_SUSPENSIVE:
            return (value->route_state == REAPER_DISCOURSE_STATE_ALLOWED ||
                    value->route_state == REAPER_DISCOURSE_STATE_DEFERRED) &&
                   value->alternate_route_bytes == 0u;
        case REAPER_DISCOURSE_ROUTE_DEFLECT:
            if (value->route_state == REAPER_DISCOURSE_STATE_DEFLECTED) {
                return required_text_valid(
                    value->alternate_route,
                    value->alternate_route_bytes,
                    128u
                );
            }
            return value->route_state == REAPER_DISCOURSE_STATE_ALLOWED &&
                   value->alternate_route_bytes == 0u;
        default:
            return 0;
    }
}

ReaperDiscourseStatus reaper_discourse_validate(
    const ReaperDiscourseEnvelope *envelope,
    ReaperDiscourseError *error
) {
    if (error != NULL) {
        error->status = REAPER_DISCOURSE_OK;
        error->field = NULL;
        error->message = NULL;
    }

    if (envelope == NULL) {
        return fail(
            error, REAPER_DISCOURSE_INVALID_ARGUMENT, "envelope",
            "discourse envelope must not be null"
        );
    }
    if (envelope->abi_version != REAPER_DISCOURSE_ABI_VERSION) {
        return fail(
            error, REAPER_DISCOURSE_UNSUPPORTED_VERSION, "abi_version",
            "unsupported discourse ABI version"
        );
    }

    if (!required_text_valid(envelope->message_id, envelope->message_id_bytes, 64u)) {
        return fail(
            error, REAPER_DISCOURSE_INVALID_IDENTITY, "message_id",
            "message id must be non-empty and at most 64 UTF-8 bytes"
        );
    }
    if (!required_text_valid(envelope->core, envelope->core_bytes, 4096u) ||
        !required_text_valid(envelope->body, envelope->body_bytes, 4096u)) {
        return fail(
            error, REAPER_DISCOURSE_INVALID_TEXT, "body",
            "core and current body must be non-empty and at most 4096 UTF-8 bytes"
        );
    }

    if (envelope->facet_count > REAPER_DISCOURSE_MAX_FACETS ||
        envelope->amendment_count > REAPER_DISCOURSE_MAX_AMENDMENTS ||
        envelope->preamble_count > REAPER_DISCOURSE_MAX_PREAMBLE ||
        envelope->allowed_topic_count > REAPER_DISCOURSE_MAX_TOPICS) {
        return fail(
            error, REAPER_DISCOURSE_RESOURCE_LIMIT, "record_count",
            "a discourse collection exceeds its versioned item limit"
        );
    }

    if (!optional_text_valid(envelope->route_reason, envelope->route_reason_bytes, 512u) ||
        !optional_text_valid(envelope->alternate_route, envelope->alternate_route_bytes, 128u) ||
        !route_is_consistent(envelope)) {
        return fail(
            error, REAPER_DISCOURSE_INVALID_ROUTE, "route",
            "route state is inconsistent with its mode or alternate destination"
        );
    }

    if (!required_text_valid(envelope->jurisdiction, envelope->jurisdiction_bytes, 128u)) {
        return fail(
            error, REAPER_DISCOURSE_INVALID_TEXT, "jurisdiction",
            "jurisdiction domain must be non-empty and at most 128 UTF-8 bytes"
        );
    }

    if (envelope->landing_steps_remaining > REAPER_DISCOURSE_MAX_LANDING_STEPS) {
        return fail(
            error, REAPER_DISCOURSE_RESOURCE_LIMIT, "landing_steps_remaining",
            "local focus step budget exceeds the limit of 64"
        );
    }
    if (envelope->landing_steps_remaining == 0u) {
        if (envelope->landing_target_bytes != 0u ||
            envelope->landing_observation_bytes != 0u) {
            return fail(
                error, REAPER_DISCOURSE_INVALID_LANDING, "landing",
                "an inactive local focus must not retain target or observation text"
            );
        }
    } else if (!required_text_valid(
                   envelope->landing_target,
                   envelope->landing_target_bytes,
                   128u
               ) ||
               !required_text_valid(
                   envelope->landing_observation,
                   envelope->landing_observation_bytes,
                   1024u
               )) {
        return fail(
            error, REAPER_DISCOURSE_INVALID_LANDING, "landing",
            "an active local focus requires bounded target and observation text"
        );
    }

    switch (envelope->hum_mode) {
        case REAPER_DISCOURSE_HUM_OFF:
            if (envelope->hum_density != 0u || envelope->hum_cadence != 0u) {
                return fail(
                    error, REAPER_DISCOURSE_INVALID_HUM, "hum",
                    "disabled background cadence requires zero density and cadence"
                );
            }
            break;
        case REAPER_DISCOURSE_HUM_STEADY:
        case REAPER_DISCOURSE_HUM_MODULATED:
            if (envelope->hum_density == 0u || envelope->hum_density > 100u ||
                envelope->hum_cadence == 0u || envelope->hum_cadence > 100u) {
                return fail(
                    error, REAPER_DISCOURSE_INVALID_HUM, "hum",
                    "active cadence density and rate must be within 1..100"
                );
            }
            break;
        default:
            return fail(
                error, REAPER_DISCOURSE_INVALID_HUM, "hum_mode",
                "unknown background cadence mode"
            );
    }

    return REAPER_DISCOURSE_OK;
}
