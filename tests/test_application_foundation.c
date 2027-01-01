#include "reaper/application_foundation.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define VIEW(text) ((rpr_str){(text), (rpr_u64)(sizeof(text) - 1U)})

static void test_user_authorization(void) {
    const RprAppPrincipal user = {
        .id = VIEW("user-1"),
        .tenant_id = VIEW("tenant-a"),
        .owner_user_id = {NULL, UINT64_C(0)},
        .kind = RPR_APP_PRINCIPAL_USER,
        .host_verified = true,
        .active = true,
        .role_mask = UINT64_C(0x02),
        .issued_at_ms = INT64_C(100),
        .expires_at_ms = INT64_C(10000)
    };
    const RprAppAccessRule rule = {
        .resource_type = VIEW("document"),
        .resource_id = VIEW("doc-1"),
        .action = VIEW("read"),
        .required_region = VIEW("EU-UA"),
        .required_role_mask = UINT64_C(0x02),
        .max_risk_score = UINT16_C(400),
        .relation_required = true
    };
    RprAppAccessRequest request = {
        .principal = &user,
        .resource_tenant_id = VIEW("tenant-a"),
        .resource_type = VIEW("document"),
        .resource_id = VIEW("doc-1"),
        .action = VIEW("read"),
        .trusted_region = VIEW("EU-UA"),
        .now_ms = INT64_C(500),
        .risk_score = UINT16_C(100),
        .relation_matches = true
    };

    assert(rpr_app_foundation_authorize(&rule, &request) == RPR_APP_FOUNDATION_OK);
    request.trusted_region = VIEW("US");
    assert(rpr_app_foundation_authorize(&rule, &request) == RPR_APP_FOUNDATION_LOCATION_DENIED);
    request.trusted_region = VIEW("EU-UA");
    request.resource_tenant_id = VIEW("tenant-b");
    assert(rpr_app_foundation_authorize(&rule, &request) == RPR_APP_FOUNDATION_TENANT_DENIED);
    request.resource_tenant_id = VIEW("tenant-a");
    request.risk_score = UINT16_C(900);
    assert(rpr_app_foundation_authorize(&rule, &request) == RPR_APP_FOUNDATION_RISK_DENIED);
    request.risk_score = UINT16_C(100);
    request.relation_matches = false;
    assert(rpr_app_foundation_authorize(&rule, &request) == RPR_APP_FOUNDATION_RELATION_DENIED);
    request.relation_matches = true;
    request.action = VIEW("delete");
    assert(rpr_app_foundation_authorize(&rule, &request) == RPR_APP_FOUNDATION_ROLE_DENIED);
    request.action = VIEW("read");
    request.now_ms = INT64_C(10000);
    assert(rpr_app_foundation_authorize(&rule, &request) == RPR_APP_FOUNDATION_EXPIRED);
}

static void test_agent_owner_jit_and_human_approval(void) {
    const RprAppPrincipal agent = {
        .id = VIEW("agent-7"),
        .tenant_id = VIEW("tenant-a"),
        .owner_user_id = VIEW("user-owner"),
        .kind = RPR_APP_PRINCIPAL_AGENT,
        .host_verified = true,
        .active = true,
        .role_mask = UINT64_C(0x04),
        .issued_at_ms = INT64_C(100),
        .expires_at_ms = INT64_C(700)
    };
    const RprAppAccessRule rule = {
        .resource_type = VIEW("payment"),
        .resource_id = VIEW("payment-9"),
        .action = VIEW("submit"),
        .required_role_mask = UINT64_C(0x04),
        .required_approver_role_mask = UINT64_C(0x08),
        .max_risk_score = UINT16_C(300),
        .max_machine_token_ttl_ms = UINT64_C(600),
        .max_jit_ttl_ms = UINT64_C(200),
        .relation_required = true,
        .jit_required = true,
        .approval_required = true,
        .independent_human_approval = true
    };
    const RprAppHumanApproval approval = {
        .subject_id = VIEW("agent-7"),
        .approver_id = VIEW("finance-reviewer"),
        .tenant_id = VIEW("tenant-a"),
        .resource_type = VIEW("payment"),
        .resource_id = VIEW("payment-9"),
        .action = VIEW("submit"),
        .approver_tenant_id = VIEW("tenant-a"),
        .approver_role_mask = UINT64_C(0x08),
        .expires_at_ms = INT64_C(300),
        .approved = true,
        .consumed = false,
        .approver_verified = true,
        .approver_is_human = true
    };
    RprAppAccessRequest request = {
        .principal = &agent,
        .resource_tenant_id = VIEW("tenant-a"),
        .resource_type = VIEW("payment"),
        .resource_id = VIEW("payment-9"),
        .action = VIEW("submit"),
        .delegated_by_user_id = VIEW("user-owner"),
        .now_ms = INT64_C(200),
        .risk_score = UINT16_C(200),
        .relation_matches = true,
        .jit_granted = true,
        .jit_expires_at_ms = INT64_C(350),
        .approval = &approval
    };

    assert(rpr_app_foundation_authorize(&rule, &request) == RPR_APP_FOUNDATION_OK);

    {
        RprAppHumanApproval altered_approval = approval;
        altered_approval.approver_verified = false;
        request.approval = &altered_approval;
        assert(rpr_app_foundation_authorize(&rule, &request) ==
               RPR_APP_FOUNDATION_APPROVAL_DENIED);
        altered_approval = approval;
        altered_approval.approver_tenant_id = VIEW("tenant-other");
        assert(rpr_app_foundation_authorize(&rule, &request) ==
               RPR_APP_FOUNDATION_APPROVAL_DENIED);
        altered_approval = approval;
        altered_approval.approver_role_mask = UINT64_C(0);
        assert(rpr_app_foundation_authorize(&rule, &request) ==
               RPR_APP_FOUNDATION_APPROVAL_DENIED);
        request.approval = &approval;
    }

    request.delegated_by_user_id = VIEW("other-user");
    assert(rpr_app_foundation_authorize(&rule, &request) == RPR_APP_FOUNDATION_OWNER_DENIED);
    request.delegated_by_user_id = VIEW("user-owner");
    request.jit_expires_at_ms = INT64_C(500);
    assert(rpr_app_foundation_authorize(&rule, &request) == RPR_APP_FOUNDATION_JIT_DENIED);
    request.jit_expires_at_ms = INT64_C(350);
    request.approval = NULL;
    assert(rpr_app_foundation_authorize(&rule, &request) == RPR_APP_FOUNDATION_APPROVAL_DENIED);
}

static void test_budget_reservation_is_all_or_none(void) {
    RprAppComputeBudget budget = {
        .token_limit = UINT64_C(100),
        .token_used = UINT64_C(20),
        .cpu_ms_limit = UINT64_C(10000),
        .cpu_ms_used = UINT64_C(2000),
        .accelerator_ms_limit = UINT64_C(1000),
        .accelerator_ms_used = UINT64_C(100)
    };
    const RprAppComputeCharge first = {
        .tokens = UINT64_C(10),
        .cpu_ms = UINT64_C(1000),
        .accelerator_ms = UINT64_C(500)
    };
    const RprAppComputeCharge rejected = {
        .tokens = UINT64_C(1),
        .cpu_ms = UINT64_C(9000),
        .accelerator_ms = UINT64_C(1)
    };

    assert(rpr_app_foundation_budget_reserve(&budget, &first) == RPR_APP_FOUNDATION_OK);
    assert(budget.token_used == UINT64_C(30));
    assert(budget.cpu_ms_used == UINT64_C(3000));
    assert(budget.accelerator_ms_used == UINT64_C(600));
    assert(rpr_app_foundation_budget_reserve(&budget, &rejected) ==
           RPR_APP_FOUNDATION_BUDGET_EXCEEDED);
    assert(budget.token_used == UINT64_C(30));
    assert(budget.cpu_ms_used == UINT64_C(3000));
    assert(budget.accelerator_ms_used == UINT64_C(600));
}

static void test_token_bucket_and_clock_rollback(void) {
    RprAppTokenBucket bucket;
    rpr_u64 retry_after = UINT64_C(0);

    assert(rpr_app_foundation_token_bucket_init(
        &bucket, UINT64_C(5), UINT64_C(5), UINT64_C(2), UINT64_C(1000),
        INT64_C(0)) == RPR_APP_FOUNDATION_OK);
    assert(rpr_app_foundation_token_bucket_consume(
        &bucket, UINT64_C(3), INT64_C(0), &retry_after) == RPR_APP_FOUNDATION_OK);
    assert(bucket.available == UINT64_C(2));
    assert(rpr_app_foundation_token_bucket_consume(
        &bucket, UINT64_C(3), INT64_C(0), &retry_after) ==
        RPR_APP_FOUNDATION_RATE_LIMITED);
    assert(retry_after == UINT64_C(1000));
    assert(bucket.available == UINT64_C(2));
    assert(rpr_app_foundation_token_bucket_consume(
        &bucket, UINT64_C(3), INT64_C(1000), &retry_after) ==
        RPR_APP_FOUNDATION_OK);
    assert(bucket.available == UINT64_C(1));
    assert(rpr_app_foundation_token_bucket_consume(
        &bucket, UINT64_C(1), INT64_C(999), &retry_after) ==
        RPR_APP_FOUNDATION_CLOCK_ROLLBACK);
}

static void test_circuit_breaker_lifecycle(void) {
    RprAppCircuitBreaker breaker;
    rpr_u64 retry_after = UINT64_C(0);

    assert(rpr_app_foundation_breaker_init(
        &breaker, UINT32_C(2), UINT64_C(1000)) == RPR_APP_FOUNDATION_OK);
    assert(rpr_app_foundation_breaker_permit(
        &breaker, INT64_C(100), &retry_after) == RPR_APP_FOUNDATION_OK);
    assert(rpr_app_foundation_breaker_failure(
        &breaker, INT64_C(100)) == RPR_APP_FOUNDATION_OK);
    assert(rpr_app_foundation_breaker_failure(
        &breaker, INT64_C(200)) == RPR_APP_FOUNDATION_OK);
    assert(breaker.state == RPR_APP_BREAKER_OPEN);
    assert(rpr_app_foundation_breaker_permit(
        &breaker, INT64_C(500), &retry_after) == RPR_APP_FOUNDATION_BREAKER_OPEN);
    assert(retry_after == UINT64_C(700));
    assert(rpr_app_foundation_breaker_permit(
        &breaker, INT64_C(1200), &retry_after) == RPR_APP_FOUNDATION_OK);
    assert(breaker.state == RPR_APP_BREAKER_HALF_OPEN);
    assert(rpr_app_foundation_breaker_permit(
        &breaker, INT64_C(1201), &retry_after) == RPR_APP_FOUNDATION_BREAKER_OPEN);
    assert(rpr_app_foundation_breaker_success(&breaker) == RPR_APP_FOUNDATION_OK);
    assert(breaker.state == RPR_APP_BREAKER_CLOSED);
    assert(rpr_app_foundation_breaker_permit(
        &breaker, INT64_C(1300), &retry_after) == RPR_APP_FOUNDATION_OK);
    assert(strcmp(rpr_app_foundation_status_name(RPR_APP_FOUNDATION_OK), "ok") == 0);
}

int main(void) {
    test_user_authorization();
    test_agent_owner_jit_and_human_approval();
    test_budget_reservation_is_all_or_none();
    test_token_bucket_and_clock_rollback();
    test_circuit_breaker_lifecycle();
    puts("Reaper application foundation tests passed.");
    return 0;
}
