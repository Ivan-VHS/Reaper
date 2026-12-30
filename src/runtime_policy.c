#include "reaper/runtime_policy.h"

#include <string.h>

static int nonempty_text(const char *value) {
    return value != NULL && value[0] != '\0';
}

ReaperRuntimePolicyStatus reaper_target_capabilities_match(
    const ReaperTargetCapabilities *required,
    const ReaperTargetCapabilities *provided) {
    if (required == NULL || provided == NULL) {
        return REAPER_RUNTIME_POLICY_INVALID_ARGUMENT;
    }
    if (required->architecture_id != provided->architecture_id ||
        required->abi_id != provided->abi_id ||
        required->pointer_bits != provided->pointer_bits ||
        required->endianness != provided->endianness ||
        (required->feature_mask & provided->feature_mask) != required->feature_mask) {
        return REAPER_RUNTIME_POLICY_INCOMPATIBLE_TARGET;
    }
    return REAPER_RUNTIME_POLICY_OK;
}

ReaperRuntimePolicyStatus reaper_runtime_extension_admit(
    const char *const *existing_ids,
    size_t existing_count,
    const char *candidate_id,
    size_t max_extensions) {
    size_t index;

    if (!nonempty_text(candidate_id) || max_extensions == 0U ||
        (existing_count > 0U && existing_ids == NULL)) {
        return REAPER_RUNTIME_POLICY_INVALID_ARGUMENT;
    }
    if (existing_count >= max_extensions) {
        return REAPER_RUNTIME_POLICY_CAPACITY_REACHED;
    }
    for (index = 0U; index < existing_count; ++index) {
        if (!nonempty_text(existing_ids[index])) {
            return REAPER_RUNTIME_POLICY_INVALID_ARGUMENT;
        }
        if (strcmp(existing_ids[index], candidate_id) == 0) {
            return REAPER_RUNTIME_POLICY_DUPLICATE_ID;
        }
    }
    return REAPER_RUNTIME_POLICY_OK;
}

ReaperRuntimePolicyStatus reaper_best_effort_select(
    const uint8_t *success_flags,
    size_t attempt_count,
    size_t fallback_index,
    size_t *selected_index,
    int *used_fallback) {
    size_t index;

    if (selected_index == NULL || used_fallback == NULL ||
        (attempt_count > 0U && success_flags == NULL)) {
        return REAPER_RUNTIME_POLICY_INVALID_ARGUMENT;
    }
    for (index = 0U; index < attempt_count; ++index) {
        if (success_flags[index] > 1U) {
            return REAPER_RUNTIME_POLICY_INVALID_ARGUMENT;
        }
        if (success_flags[index] == 1U) {
            *selected_index = index;
            *used_fallback = 0;
            return REAPER_RUNTIME_POLICY_OK;
        }
    }
    *selected_index = fallback_index;
    *used_fallback = 1;
    return REAPER_RUNTIME_POLICY_OK;
}

ReaperRuntimePolicyStatus reaper_update_policy_validate(
    const ReaperUpdateRule *rules,
    size_t rule_count) {
    size_t left;

    if (rule_count == 0U) {
        return REAPER_RUNTIME_POLICY_EMPTY_UPDATE_POLICY;
    }
    if (rules == NULL || rule_count > 1024U) {
        return REAPER_RUNTIME_POLICY_INVALID_ARGUMENT;
    }
    for (left = 0U; left < rule_count; ++left) {
        size_t right;
        if (!nonempty_text(rules[left].topic) || rules[left].max_pending == 0U ||
            (rules[left].delivery_mode != REAPER_UPDATE_BEST_EFFORT &&
             rules[left].delivery_mode != REAPER_UPDATE_AT_MOST_ONCE &&
             rules[left].delivery_mode != REAPER_UPDATE_AT_LEAST_ONCE)) {
            return REAPER_RUNTIME_POLICY_INVALID_ARGUMENT;
        }
        for (right = left + 1U; right < rule_count; ++right) {
            if (rules[right].topic != NULL &&
                strcmp(rules[left].topic, rules[right].topic) == 0) {
                return REAPER_RUNTIME_POLICY_DUPLICATE_ID;
            }
        }
    }
    return REAPER_RUNTIME_POLICY_OK;
}

ReaperRuntimePolicyStatus reaper_update_stream_decide(
    const ReaperUpdateRule *rules,
    size_t rule_count,
    const char *topic,
    size_t current_pending,
    size_t incoming,
    ReaperUpdateDecision *decision,
    size_t *remaining_capacity) {
    size_t index;
    ReaperRuntimePolicyStatus status;

    if (!nonempty_text(topic) || decision == NULL || remaining_capacity == NULL) {
        return REAPER_RUNTIME_POLICY_INVALID_ARGUMENT;
    }
    status = reaper_update_policy_validate(rules, rule_count);
    if (status != REAPER_RUNTIME_POLICY_OK) {
        return status;
    }
    for (index = 0U; index < rule_count; ++index) {
        const ReaperUpdateRule *rule = &rules[index];
        if (strcmp(rule->topic, topic) == 0) {
            size_t available;
            if (current_pending > rule->max_pending) {
                return REAPER_RUNTIME_POLICY_INVALID_ARGUMENT;
            }
            available = rule->max_pending - current_pending;
            *remaining_capacity = available;
            if (incoming <= available) {
                *decision = REAPER_UPDATE_ACCEPT;
                *remaining_capacity = available - incoming;
                return REAPER_RUNTIME_POLICY_OK;
            }
            if (rule->delivery_mode == REAPER_UPDATE_BEST_EFFORT) {
                *decision = REAPER_UPDATE_DROP_NEW;
            } else if (rule->delivery_mode == REAPER_UPDATE_AT_MOST_ONCE) {
                *decision = REAPER_UPDATE_REJECT;
            } else {
                *decision = REAPER_UPDATE_BACKPRESSURE;
            }
            return REAPER_RUNTIME_POLICY_OK;
        }
    }
    return REAPER_RUNTIME_POLICY_NOT_FOUND;
}

ReaperRuntimePolicyStatus reaper_growth_shape(
    size_t current,
    size_t requested,
    size_t maximum,
    size_t quantum,
    size_t *accepted,
    size_t *available) {
    size_t shaped;

    if (accepted == NULL || available == NULL || quantum == 0U || current > maximum) {
        return REAPER_RUNTIME_POLICY_INVALID_ARGUMENT;
    }
    *available = maximum - current;
    shaped = requested < *available ? requested : *available;
    shaped -= shaped % quantum;
    *accepted = shaped;
    return REAPER_RUNTIME_POLICY_OK;
}
