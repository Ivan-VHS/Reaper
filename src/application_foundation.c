#include "reaper/application_foundation.h"

#include <limits.h>

static rpr_bool app_text_present(rpr_str value) {
    return rpr_str_is_valid(value) && value.len > UINT64_C(0);
}

static rpr_bool app_optional_text_valid(rpr_str value) {
    return rpr_str_is_valid(value);
}

static rpr_bool app_approval_matches(
    const RprAppHumanApproval *approval,
    const RprAppAccessRequest *request,
    const RprAppAccessRule *rule
) {
    const RprAppPrincipal *principal = request->principal;

    if (approval == NULL || !approval->approved || approval->consumed ||
        !approval->approver_verified || !approval->approver_is_human ||
        approval->expires_at_ms <= request->now_ms) {
        return false;
    }
    if (!app_text_present(approval->subject_id) ||
        !app_text_present(approval->approver_id) ||
        !app_text_present(approval->tenant_id) ||
        !app_text_present(approval->resource_type) ||
        !app_text_present(approval->resource_id) ||
        !app_text_present(approval->action) ||
        !app_text_present(approval->approver_tenant_id)) {
        return false;
    }
    if (!rpr_str_equal(approval->subject_id, principal->id) ||
        !rpr_str_equal(approval->tenant_id, request->resource_tenant_id) ||
        !rpr_str_equal(approval->approver_tenant_id, request->resource_tenant_id) ||
        !rpr_str_equal(approval->resource_type, rule->resource_type) ||
        !rpr_str_equal(approval->resource_id, rule->resource_id) ||
        !rpr_str_equal(approval->action, rule->action) ||
        (approval->approver_role_mask & rule->required_approver_role_mask) !=
            rule->required_approver_role_mask) {
        return false;
    }
    if (rule->independent_human_approval) {
        if (rpr_str_equal(approval->approver_id, principal->id)) {
            return false;
        }
        if (principal->kind != RPR_APP_PRINCIPAL_USER &&
            rpr_str_equal(approval->approver_id, principal->owner_user_id)) {
            return false;
        }
    }
    return true;
}

RprAppFoundationStatus rpr_app_foundation_authorize(
    const RprAppAccessRule *rule,
    const RprAppAccessRequest *request
) {
    const RprAppPrincipal *principal;
    rpr_u64 principal_ttl;

    if (rule == NULL || request == NULL || request->principal == NULL) {
        return RPR_APP_FOUNDATION_INVALID_ARGUMENT;
    }
    principal = request->principal;

    if (!app_text_present(rule->resource_type) ||
        !app_text_present(rule->resource_id) ||
        !app_text_present(rule->action) ||
        !app_text_present(request->resource_tenant_id) ||
        !app_text_present(request->resource_type) ||
        !app_text_present(request->resource_id) ||
        !app_text_present(request->action) ||
        !app_optional_text_valid(rule->required_region) ||
        !app_optional_text_valid(request->trusted_region) ||
        !app_text_present(principal->id) ||
        !app_text_present(principal->tenant_id) ||
        !app_optional_text_valid(principal->owner_user_id) ||
        !app_optional_text_valid(request->delegated_by_user_id) ||
        request->now_ms < 0 || principal->issued_at_ms < 0 ||
        principal->expires_at_ms < 0 ||
        request->risk_score > REAPER_APP_RISK_SCORE_MAX ||
        rule->max_risk_score > REAPER_APP_RISK_SCORE_MAX ||
        principal->expires_at_ms <= principal->issued_at_ms) {
        return RPR_APP_FOUNDATION_INVALID_ARGUMENT;
    }

    if (!principal->host_verified) {
        return RPR_APP_FOUNDATION_UNAUTHENTICATED;
    }
    if (!principal->active) {
        return RPR_APP_FOUNDATION_PRINCIPAL_DISABLED;
    }
    if (principal->issued_at_ms > request->now_ms ||
        principal->expires_at_ms <= request->now_ms) {
        return RPR_APP_FOUNDATION_EXPIRED;
    }

    if (!rpr_str_equal(principal->tenant_id, request->resource_tenant_id)) {
        return RPR_APP_FOUNDATION_TENANT_DENIED;
    }
    if (!rpr_str_equal(rule->resource_type, request->resource_type) ||
        !rpr_str_equal(rule->resource_id, request->resource_id) ||
        !rpr_str_equal(rule->action, request->action)) {
        return RPR_APP_FOUNDATION_ROLE_DENIED;
    }
    if ((principal->role_mask & rule->required_role_mask) != rule->required_role_mask) {
        return RPR_APP_FOUNDATION_ROLE_DENIED;
    }
    if (request->risk_score > rule->max_risk_score) {
        return RPR_APP_FOUNDATION_RISK_DENIED;
    }
    if (app_text_present(rule->required_region) &&
        !rpr_str_equal(rule->required_region, request->trusted_region)) {
        return RPR_APP_FOUNDATION_LOCATION_DENIED;
    }
    if (rule->relation_required && !request->relation_matches) {
        return RPR_APP_FOUNDATION_RELATION_DENIED;
    }

    if (principal->kind == RPR_APP_PRINCIPAL_AGENT ||
        principal->kind == RPR_APP_PRINCIPAL_SERVICE) {
        if (!app_text_present(principal->owner_user_id) ||
            !app_text_present(request->delegated_by_user_id) ||
            !rpr_str_equal(principal->owner_user_id, request->delegated_by_user_id)) {
            return RPR_APP_FOUNDATION_OWNER_DENIED;
        }
        if (rule->max_machine_token_ttl_ms == UINT64_C(0)) {
            return RPR_APP_FOUNDATION_INVALID_ARGUMENT;
        }
        principal_ttl = (rpr_u64)(principal->expires_at_ms - principal->issued_at_ms);
        if (principal_ttl > rule->max_machine_token_ttl_ms) {
            return RPR_APP_FOUNDATION_EXPIRED;
        }
    } else if (principal->kind != RPR_APP_PRINCIPAL_USER) {
        return RPR_APP_FOUNDATION_INVALID_ARGUMENT;
    }

    if (rule->jit_required) {
        rpr_u64 jit_ttl;
        if (!request->jit_granted || request->jit_expires_at_ms <= request->now_ms ||
            rule->max_jit_ttl_ms == UINT64_C(0)) {
            return RPR_APP_FOUNDATION_JIT_DENIED;
        }
        jit_ttl = (rpr_u64)(request->jit_expires_at_ms - request->now_ms);
        if (jit_ttl > rule->max_jit_ttl_ms) {
            return RPR_APP_FOUNDATION_JIT_DENIED;
        }
    }

    if (rule->approval_required &&
        !app_approval_matches(request->approval, request, rule)) {
        return RPR_APP_FOUNDATION_APPROVAL_DENIED;
    }

    return RPR_APP_FOUNDATION_OK;
}

RprAppFoundationStatus rpr_app_foundation_budget_reserve(
    RprAppComputeBudget *budget,
    const RprAppComputeCharge *charge
) {
    if (budget == NULL || charge == NULL ||
        budget->token_used > budget->token_limit ||
        budget->cpu_ms_used > budget->cpu_ms_limit ||
        budget->accelerator_ms_used > budget->accelerator_ms_limit) {
        return RPR_APP_FOUNDATION_INVALID_ARGUMENT;
    }
    if (charge->tokens > budget->token_limit - budget->token_used ||
        charge->cpu_ms > budget->cpu_ms_limit - budget->cpu_ms_used ||
        charge->accelerator_ms >
            budget->accelerator_ms_limit - budget->accelerator_ms_used) {
        return RPR_APP_FOUNDATION_BUDGET_EXCEEDED;
    }

    budget->token_used += charge->tokens;
    budget->cpu_ms_used += charge->cpu_ms;
    budget->accelerator_ms_used += charge->accelerator_ms;
    return RPR_APP_FOUNDATION_OK;
}

RprAppFoundationStatus rpr_app_foundation_token_bucket_init(
    RprAppTokenBucket *bucket,
    rpr_u64 capacity,
    rpr_u64 initial_tokens,
    rpr_u64 refill_amount,
    rpr_u64 refill_interval_ms,
    rpr_i64 now_ms
) {
    if (bucket == NULL || capacity == UINT64_C(0) ||
        initial_tokens > capacity || refill_amount == UINT64_C(0) ||
        refill_interval_ms == UINT64_C(0) || now_ms < 0) {
        return RPR_APP_FOUNDATION_INVALID_ARGUMENT;
    }

    bucket->capacity = capacity;
    bucket->available = initial_tokens;
    bucket->refill_amount = refill_amount;
    bucket->refill_interval_ms = refill_interval_ms;
    bucket->last_refill_ms = now_ms;
    return RPR_APP_FOUNDATION_OK;
}

RprAppFoundationStatus rpr_app_foundation_token_bucket_consume(
    RprAppTokenBucket *bucket,
    rpr_u64 cost,
    rpr_i64 now_ms,
    rpr_u64 *retry_after_ms
) {
    rpr_u64 elapsed_ms;
    rpr_u64 periods;
    rpr_u64 deficit;

    if (retry_after_ms != NULL) {
        *retry_after_ms = UINT64_C(0);
    }
    if (bucket == NULL || now_ms < 0 ||
        bucket->capacity == UINT64_C(0) ||
        bucket->available > bucket->capacity ||
        bucket->refill_amount == UINT64_C(0) ||
        bucket->refill_interval_ms == UINT64_C(0) ||
        bucket->last_refill_ms < 0 || cost > bucket->capacity) {
        return RPR_APP_FOUNDATION_INVALID_ARGUMENT;
    }
    if (now_ms < bucket->last_refill_ms) {
        return RPR_APP_FOUNDATION_CLOCK_ROLLBACK;
    }

    elapsed_ms = (rpr_u64)(now_ms - bucket->last_refill_ms);
    periods = elapsed_ms / bucket->refill_interval_ms;
    if (periods > UINT64_C(0)) {
        const rpr_u64 missing = bucket->capacity - bucket->available;
        const rpr_u64 periods_to_fill =
            missing / bucket->refill_amount +
            (missing % bucket->refill_amount == UINT64_C(0) ? UINT64_C(0) : UINT64_C(1));

        if (periods >= periods_to_fill) {
            bucket->available = bucket->capacity;
        } else {
            /* periods * refill_amount is strictly less than missing. */
            bucket->available += periods * bucket->refill_amount;
        }
        /* The increment cannot exceed now_ms because it is derived from elapsed_ms. */
        bucket->last_refill_ms += (rpr_i64)(periods * bucket->refill_interval_ms);
    }

    if (bucket->available >= cost) {
        bucket->available -= cost;
        return RPR_APP_FOUNDATION_OK;
    }

    deficit = cost - bucket->available;
    if (retry_after_ms != NULL) {
        const rpr_u64 periods_needed =
            deficit / bucket->refill_amount +
            (deficit % bucket->refill_amount == UINT64_C(0) ? UINT64_C(0) : UINT64_C(1));
        const rpr_u64 remainder_ms =
            (rpr_u64)(now_ms - bucket->last_refill_ms) % bucket->refill_interval_ms;
        if (periods_needed > UINT64_MAX / bucket->refill_interval_ms) {
            *retry_after_ms = UINT64_MAX;
        } else {
            const rpr_u64 wait_ms = periods_needed * bucket->refill_interval_ms;
            *retry_after_ms = wait_ms > remainder_ms ? wait_ms - remainder_ms : UINT64_C(0);
        }
    }
    return RPR_APP_FOUNDATION_RATE_LIMITED;
}

RprAppFoundationStatus rpr_app_foundation_breaker_init(
    RprAppCircuitBreaker *breaker,
    uint32_t failure_threshold,
    rpr_u64 cooldown_ms
) {
    if (breaker == NULL || failure_threshold == UINT32_C(0) ||
        cooldown_ms == UINT64_C(0)) {
        return RPR_APP_FOUNDATION_INVALID_ARGUMENT;
    }
    breaker->state = RPR_APP_BREAKER_CLOSED;
    breaker->failure_threshold = failure_threshold;
    breaker->consecutive_failures = UINT32_C(0);
    breaker->cooldown_ms = cooldown_ms;
    breaker->opened_at_ms = INT64_C(0);
    breaker->probe_in_flight = false;
    return RPR_APP_FOUNDATION_OK;
}

RprAppFoundationStatus rpr_app_foundation_breaker_permit(
    RprAppCircuitBreaker *breaker,
    rpr_i64 now_ms,
    rpr_u64 *retry_after_ms
) {
    rpr_u64 elapsed_ms;

    if (retry_after_ms != NULL) {
        *retry_after_ms = UINT64_C(0);
    }
    if (breaker == NULL || now_ms < 0 ||
        breaker->failure_threshold == UINT32_C(0) ||
        breaker->cooldown_ms == UINT64_C(0)) {
        return RPR_APP_FOUNDATION_INVALID_ARGUMENT;
    }

    if (breaker->state == RPR_APP_BREAKER_CLOSED) {
        return RPR_APP_FOUNDATION_OK;
    }
    if (breaker->state == RPR_APP_BREAKER_OPEN) {
        if (now_ms < breaker->opened_at_ms) {
            return RPR_APP_FOUNDATION_CLOCK_ROLLBACK;
        }
        elapsed_ms = (rpr_u64)(now_ms - breaker->opened_at_ms);
        if (elapsed_ms < breaker->cooldown_ms) {
            if (retry_after_ms != NULL) {
                *retry_after_ms = breaker->cooldown_ms - elapsed_ms;
            }
            return RPR_APP_FOUNDATION_BREAKER_OPEN;
        }
        breaker->state = RPR_APP_BREAKER_HALF_OPEN;
        breaker->probe_in_flight = false;
    } else if (breaker->state != RPR_APP_BREAKER_HALF_OPEN) {
        return RPR_APP_FOUNDATION_INVALID_STATE;
    }

    if (breaker->probe_in_flight) {
        return RPR_APP_FOUNDATION_BREAKER_OPEN;
    }
    breaker->probe_in_flight = true;
    return RPR_APP_FOUNDATION_OK;
}

RprAppFoundationStatus rpr_app_foundation_breaker_success(
    RprAppCircuitBreaker *breaker
) {
    if (breaker == NULL ||
        (breaker->state != RPR_APP_BREAKER_CLOSED &&
         breaker->state != RPR_APP_BREAKER_HALF_OPEN)) {
        return RPR_APP_FOUNDATION_INVALID_STATE;
    }
    breaker->state = RPR_APP_BREAKER_CLOSED;
    breaker->consecutive_failures = UINT32_C(0);
    breaker->opened_at_ms = INT64_C(0);
    breaker->probe_in_flight = false;
    return RPR_APP_FOUNDATION_OK;
}

RprAppFoundationStatus rpr_app_foundation_breaker_failure(
    RprAppCircuitBreaker *breaker,
    rpr_i64 now_ms
) {
    if (breaker == NULL || now_ms < 0 ||
        breaker->failure_threshold == UINT32_C(0) ||
        breaker->cooldown_ms == UINT64_C(0)) {
        return RPR_APP_FOUNDATION_INVALID_ARGUMENT;
    }
    if (breaker->state == RPR_APP_BREAKER_OPEN) {
        return RPR_APP_FOUNDATION_INVALID_STATE;
    }
    if (breaker->state == RPR_APP_BREAKER_HALF_OPEN) {
        breaker->state = RPR_APP_BREAKER_OPEN;
        breaker->opened_at_ms = now_ms;
        breaker->probe_in_flight = false;
        return RPR_APP_FOUNDATION_OK;
    }
    if (breaker->state != RPR_APP_BREAKER_CLOSED) {
        return RPR_APP_FOUNDATION_INVALID_STATE;
    }
    if (breaker->consecutive_failures < UINT32_MAX) {
        ++breaker->consecutive_failures;
    }
    if (breaker->consecutive_failures >= breaker->failure_threshold) {
        breaker->state = RPR_APP_BREAKER_OPEN;
        breaker->opened_at_ms = now_ms;
        breaker->probe_in_flight = false;
    }
    return RPR_APP_FOUNDATION_OK;
}

const char *rpr_app_foundation_status_name(RprAppFoundationStatus status) {
    switch (status) {
        case RPR_APP_FOUNDATION_OK: return "ok";
        case RPR_APP_FOUNDATION_INVALID_ARGUMENT: return "invalid_argument";
        case RPR_APP_FOUNDATION_UNAUTHENTICATED: return "unauthenticated";
        case RPR_APP_FOUNDATION_PRINCIPAL_DISABLED: return "principal_disabled";
        case RPR_APP_FOUNDATION_EXPIRED: return "expired";
        case RPR_APP_FOUNDATION_TENANT_DENIED: return "tenant_denied";
        case RPR_APP_FOUNDATION_LOCATION_DENIED: return "location_denied";
        case RPR_APP_FOUNDATION_OWNER_DENIED: return "owner_denied";
        case RPR_APP_FOUNDATION_ROLE_DENIED: return "role_denied";
        case RPR_APP_FOUNDATION_RELATION_DENIED: return "relation_denied";
        case RPR_APP_FOUNDATION_RISK_DENIED: return "risk_denied";
        case RPR_APP_FOUNDATION_JIT_DENIED: return "jit_denied";
        case RPR_APP_FOUNDATION_APPROVAL_DENIED: return "approval_denied";
        case RPR_APP_FOUNDATION_BUDGET_EXCEEDED: return "budget_exceeded";
        case RPR_APP_FOUNDATION_RATE_LIMITED: return "rate_limited";
        case RPR_APP_FOUNDATION_CLOCK_ROLLBACK: return "clock_rollback";
        case RPR_APP_FOUNDATION_BREAKER_OPEN: return "breaker_open";
        case RPR_APP_FOUNDATION_INVALID_STATE: return "invalid_state";
        default: return "unknown";
    }
}
