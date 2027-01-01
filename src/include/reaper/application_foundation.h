#ifndef REAPER_APPLICATION_FOUNDATION_H
#define REAPER_APPLICATION_FOUNDATION_H

/*
 * Reaper Application Foundation 2026, native contract layer v1.
 *
 * Authentication, persistence, locking, cryptographic verification and
 * process isolation belong to the host. This module evaluates already
 * verified claims and bounded local state; it does not mint credentials,
 * verify WebAuthn assertions, persist budgets or execute external actions.
 */

#include "reaper/strict_types_v1.h"

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_APPLICATION_FOUNDATION_ABI_VERSION UINT32_C(1)
#define REAPER_APP_RISK_SCORE_MAX UINT16_C(1000)

typedef enum {
    RPR_APP_FOUNDATION_OK = 0,
    RPR_APP_FOUNDATION_INVALID_ARGUMENT,
    RPR_APP_FOUNDATION_UNAUTHENTICATED,
    RPR_APP_FOUNDATION_PRINCIPAL_DISABLED,
    RPR_APP_FOUNDATION_EXPIRED,
    RPR_APP_FOUNDATION_TENANT_DENIED,
    RPR_APP_FOUNDATION_LOCATION_DENIED,
    RPR_APP_FOUNDATION_OWNER_DENIED,
    RPR_APP_FOUNDATION_ROLE_DENIED,
    RPR_APP_FOUNDATION_RELATION_DENIED,
    RPR_APP_FOUNDATION_RISK_DENIED,
    RPR_APP_FOUNDATION_JIT_DENIED,
    RPR_APP_FOUNDATION_APPROVAL_DENIED,
    RPR_APP_FOUNDATION_BUDGET_EXCEEDED,
    RPR_APP_FOUNDATION_RATE_LIMITED,
    RPR_APP_FOUNDATION_CLOCK_ROLLBACK,
    RPR_APP_FOUNDATION_BREAKER_OPEN,
    RPR_APP_FOUNDATION_INVALID_STATE
} RprAppFoundationStatus;

typedef enum {
    RPR_APP_PRINCIPAL_USER = 1,
    RPR_APP_PRINCIPAL_AGENT = 2,
    RPR_APP_PRINCIPAL_SERVICE = 3
} RprAppPrincipalKind;

/*
 * host_verified is set only after a host has verified the authentication
 * mechanism (for example, a WebAuthn/passkey assertion or a signed workload
 * identity). This C record is not proof of authentication by itself.
 *
 * Agents and services must carry a non-empty owner_user_id and a short-lived
 * issued_at_ms/expires_at_ms interval. The host remains responsible for
 * signature verification, token revocation and secure storage.
 */
typedef struct {
    rpr_str id;
    rpr_str tenant_id;
    rpr_str owner_user_id;
    RprAppPrincipalKind kind;
    rpr_bool host_verified;
    rpr_bool active;
    rpr_u64 role_mask;
    rpr_i64 issued_at_ms;
    rpr_i64 expires_at_ms;
} RprAppPrincipal;

typedef struct {
    rpr_str subject_id;
    rpr_str approver_id;
    rpr_str tenant_id;
    rpr_str resource_type;
    rpr_str resource_id;
    rpr_str action;
    rpr_str approver_tenant_id;
    rpr_u64 approver_role_mask;
    rpr_i64 expires_at_ms;
    rpr_bool approved;
    rpr_bool consumed;
    rpr_bool approver_verified;
    rpr_bool approver_is_human;
} RprAppHumanApproval;

/*
 * Rules are exact-match records. Wildcard resource/action rules are
 * intentionally not part of v1; callers select a concrete rule from a
 * trusted, versioned policy store before calling authorize().
 */
typedef struct {
    rpr_str resource_type;
    rpr_str resource_id;
    rpr_str action;
    rpr_str required_region;
    rpr_u64 required_role_mask;
    rpr_u64 required_approver_role_mask;
    uint16_t max_risk_score;
    rpr_u64 max_machine_token_ttl_ms;
    rpr_u64 max_jit_ttl_ms;
    rpr_bool relation_required;
    rpr_bool jit_required;
    rpr_bool approval_required;
    rpr_bool independent_human_approval;
} RprAppAccessRule;

typedef struct {
    const RprAppPrincipal *principal;
    rpr_str resource_tenant_id;
    rpr_str resource_type;
    rpr_str resource_id;
    rpr_str action;
    rpr_str trusted_region;
    rpr_str delegated_by_user_id;
    rpr_i64 now_ms;
    uint16_t risk_score;
    rpr_bool relation_matches;
    rpr_bool jit_granted;
    rpr_i64 jit_expires_at_ms;
    const RprAppHumanApproval *approval;
} RprAppAccessRequest;

/*
 * Evaluate a host-authenticated principal against one exact policy rule.
 * ReBAC relation_matches and JIT grants are supplied by trusted host
 * adapters. A successful result is an admission decision, not an operation:
 * the host must still perform the action and durably consume any approval
 * in the same transaction as its protected mutation.
 */
RprAppFoundationStatus rpr_app_foundation_authorize(
    const RprAppAccessRule *rule,
    const RprAppAccessRequest *request
);

typedef struct {
    rpr_u64 token_limit;
    rpr_u64 token_used;
    rpr_u64 cpu_ms_limit;
    rpr_u64 cpu_ms_used;
    rpr_u64 accelerator_ms_limit;
    rpr_u64 accelerator_ms_used;
} RprAppComputeBudget;

typedef struct {
    rpr_u64 tokens;
    rpr_u64 cpu_ms;
    rpr_u64 accelerator_ms;
} RprAppComputeCharge;

/*
 * Reserve all three resource dimensions atomically in caller-owned state.
 * The caller must serialize concurrent reservations and persist the ledger
 * when a durable per-user/per-agent budget is required.
 */
RprAppFoundationStatus rpr_app_foundation_budget_reserve(
    RprAppComputeBudget *budget,
    const RprAppComputeCharge *charge
);

typedef struct {
    rpr_u64 capacity;
    rpr_u64 available;
    rpr_u64 refill_amount;
    rpr_u64 refill_interval_ms;
    rpr_i64 last_refill_ms;
} RprAppTokenBucket;

RprAppFoundationStatus rpr_app_foundation_token_bucket_init(
    RprAppTokenBucket *bucket,
    rpr_u64 capacity,
    rpr_u64 initial_tokens,
    rpr_u64 refill_amount,
    rpr_u64 refill_interval_ms,
    rpr_i64 now_ms
);

/*
 * Consume a bounded number of tokens. On RATE_LIMITED, retry_after_ms
 * receives the earliest whole-refill interval at which cost may be met.
 * The bucket is caller-owned and requires external synchronization.
 */
RprAppFoundationStatus rpr_app_foundation_token_bucket_consume(
    RprAppTokenBucket *bucket,
    rpr_u64 cost,
    rpr_i64 now_ms,
    rpr_u64 *retry_after_ms
);

typedef enum {
    RPR_APP_BREAKER_CLOSED = 0,
    RPR_APP_BREAKER_OPEN = 1,
    RPR_APP_BREAKER_HALF_OPEN = 2
} RprAppCircuitState;

typedef struct {
    RprAppCircuitState state;
    uint32_t failure_threshold;
    uint32_t consecutive_failures;
    rpr_u64 cooldown_ms;
    rpr_i64 opened_at_ms;
    rpr_bool probe_in_flight;
} RprAppCircuitBreaker;

RprAppFoundationStatus rpr_app_foundation_breaker_init(
    RprAppCircuitBreaker *breaker,
    uint32_t failure_threshold,
    rpr_u64 cooldown_ms
);

/* Only one half-open probe may be in flight per caller-synchronized breaker. */
RprAppFoundationStatus rpr_app_foundation_breaker_permit(
    RprAppCircuitBreaker *breaker,
    rpr_i64 now_ms,
    rpr_u64 *retry_after_ms
);

RprAppFoundationStatus rpr_app_foundation_breaker_success(
    RprAppCircuitBreaker *breaker
);

RprAppFoundationStatus rpr_app_foundation_breaker_failure(
    RprAppCircuitBreaker *breaker,
    rpr_i64 now_ms
);

const char *rpr_app_foundation_status_name(RprAppFoundationStatus status);

#ifdef __cplusplus
}
#endif

#endif
