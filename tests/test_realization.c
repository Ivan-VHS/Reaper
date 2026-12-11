#include "reaper/realization.h"
#include "reaper/realization_evolution_gate.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint32_t value;
    int execution_fails;
    int verification_fails;
    int invalid_digest;
    int restore_fails;
    int global_verification_fails;
    unsigned global_verification_calls;
} TestContext;

static int capture_state(void *context, uint8_t *snapshot,
                         size_t capacity, size_t *snapshot_size) {
    const TestContext *test = (const TestContext *)context;
    if (test == NULL || snapshot == NULL || snapshot_size == NULL ||
        capacity < sizeof(test->value)) return 0;
    memcpy(snapshot, &test->value, sizeof(test->value));
    *snapshot_size = sizeof(test->value);
    return 1;
}

static int execute_feature(void *context) {
    TestContext *test = (TestContext *)context;
    if (test == NULL) return 0;
    ++test->value;
    return test->execution_fails == 0;
}

static int verify_feature(void *context,
                          char evidence_digest[REAPER_REALIZATION_DIGEST_HEX_SIZE]) {
    const TestContext *test = (const TestContext *)context;
    if (test == NULL || test->verification_fails != 0) return 0;
    if (test->invalid_digest != 0) {
        (void)snprintf(evidence_digest, REAPER_REALIZATION_DIGEST_HEX_SIZE, "not-a-digest");
        return 1;
    }
    memset(evidence_digest, 'a', 64U);
    evidence_digest[64] = '\0';
    return test->value > 0U;
}

static int restore_state(void *context, const uint8_t *snapshot,
                         size_t snapshot_size) {
    TestContext *test = (TestContext *)context;
    if (test == NULL || snapshot == NULL ||
        snapshot_size != sizeof(test->value) || test->restore_fails != 0)
        return 0;
    memcpy(&test->value, snapshot, sizeof(test->value));
    return 1;
}

static int verify_whole_ledger(void *context,
                               const ReaperRealizationEntry *entries,
                               size_t count,
                               const char sealed_digest[REAPER_REALIZATION_DIGEST_HEX_SIZE]) {
    TestContext *test = (TestContext *)context;
    if (test == NULL || entries == NULL || count == 0U ||
        sealed_digest == NULL || strlen(sealed_digest) != 64U)
        return 0;
    ++test->global_verification_calls;
    for (size_t index = 0U; index < count; ++index) {
        if (entries[index].state != REAPER_REALIZATION_VERIFIED ||
            strlen(entries[index].evidence_digest) != 64U)
            return 0;
    }
    return test->global_verification_fails == 0;
}

static ReaperRealizationCallbacks test_callbacks(void) {
    ReaperRealizationCallbacks callbacks = {
        capture_state,
        execute_feature,
        verify_feature,
        restore_state
    };
    return callbacks;
}

static void declarations_are_not_implementations(void) {
    ReaperRealizationLedger ledger;
    TestContext context = {0};
    uint8_t snapshot[sizeof(context.value)];
    char digest[REAPER_REALIZATION_DIGEST_HEX_SIZE];

    assert(reaper_realization_init(&ledger) == REAPER_REALIZATION_OK);
    assert(reaper_realization_declare(&ledger, "feature.alpha", 1U, &context) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_run(&ledger, "feature.alpha", snapshot, sizeof(snapshot)) ==
           REAPER_REALIZATION_NOT_IMPLEMENTED);
    assert(reaper_realization_find(&ledger, "feature.alpha")->state ==
           REAPER_REALIZATION_DECLARED);
    assert(reaper_realization_seal(&ledger, verify_whole_ledger, &context, digest) ==
           REAPER_REALIZATION_INCOMPLETE);
    assert(context.value == 0U);
}

static void verified_execution_is_released_only_after_global_seal(void) {
    ReaperRealizationLedger ledger;
    TestContext context = {0};
    ReaperRealizationCallbacks callbacks = test_callbacks();
    uint8_t snapshot[sizeof(context.value)];
    char digest[REAPER_REALIZATION_DIGEST_HEX_SIZE];

    assert(reaper_realization_init(&ledger) == REAPER_REALIZATION_OK);
    assert(reaper_realization_declare(&ledger, "feature.alpha", 1U, &context) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_bind(&ledger, "feature.alpha", &callbacks) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_find(&ledger, "feature.alpha")->state ==
           REAPER_REALIZATION_IMPLEMENTED);
    assert(reaper_realization_run(&ledger, "feature.alpha", snapshot, sizeof(snapshot)) ==
           REAPER_REALIZATION_OK);
    assert(context.value == 1U);
    assert(reaper_realization_find(&ledger, "feature.alpha")->state ==
           REAPER_REALIZATION_VERIFIED);
    assert(reaper_realization_seal(&ledger, verify_whole_ledger, &context, digest) ==
           REAPER_REALIZATION_OK);
    assert(ledger.sealed == 1U);
    assert(reaper_realization_find(&ledger, "feature.alpha")->state ==
           REAPER_REALIZATION_RELEASED);
    assert(strcmp(digest, ledger.digest) == 0);
    assert(strlen(digest) == 64U);
    assert(reaper_realization_run(&ledger, "feature.alpha", snapshot, sizeof(snapshot)) ==
           REAPER_REALIZATION_SEALED);
    assert(reaper_realization_declare(&ledger, "feature.beta", 1U, &context) ==
           REAPER_REALIZATION_SEALED);
    assert(reaper_realization_seal(&ledger, verify_whole_ledger, &context, digest) ==
           REAPER_REALIZATION_OK);
    assert(context.global_verification_calls == 1U);
}

static void execution_failure_restores_the_complete_snapshot(void) {
    ReaperRealizationLedger ledger;
    TestContext context = {7U, 1, 0, 0, 0, 0, 0};
    ReaperRealizationCallbacks callbacks = test_callbacks();
    uint8_t snapshot[sizeof(context.value)];

    assert(reaper_realization_init(&ledger) == REAPER_REALIZATION_OK);
    assert(reaper_realization_declare(&ledger, "feature.execution-failure", 1U, &context) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_bind(&ledger, "feature.execution-failure", &callbacks) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_run(&ledger, "feature.execution-failure", snapshot, sizeof(snapshot)) ==
           REAPER_REALIZATION_EXECUTION_FAILED);
    assert(context.value == 7U);
    assert(reaper_realization_find(&ledger, "feature.execution-failure")->state ==
           REAPER_REALIZATION_IMPLEMENTED);
}

static void post_verification_failure_restores_state(void) {
    ReaperRealizationLedger ledger;
    TestContext context = {9U, 0, 1, 0, 0, 0, 0};
    ReaperRealizationCallbacks callbacks = test_callbacks();
    uint8_t snapshot[sizeof(context.value)];

    assert(reaper_realization_init(&ledger) == REAPER_REALIZATION_OK);
    assert(reaper_realization_declare(&ledger, "feature.verify-failure", 1U, &context) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_bind(&ledger, "feature.verify-failure", &callbacks) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_run(&ledger, "feature.verify-failure", snapshot, sizeof(snapshot)) ==
           REAPER_REALIZATION_POST_VERIFY_FAILED);
    assert(context.value == 9U);
    assert(reaper_realization_find(&ledger, "feature.verify-failure")->state ==
           REAPER_REALIZATION_IMPLEMENTED);
}

static void malformed_evidence_and_rollback_failure_fail_closed(void) {
    ReaperRealizationLedger ledger;
    TestContext context = {2U, 0, 0, 1, 0, 0, 0};
    ReaperRealizationCallbacks callbacks = test_callbacks();
    uint8_t snapshot[sizeof(context.value)];

    assert(reaper_realization_init(&ledger) == REAPER_REALIZATION_OK);
    assert(reaper_realization_declare(&ledger, "feature.bad-digest", 1U, &context) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_bind(&ledger, "feature.bad-digest", &callbacks) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_run(&ledger, "feature.bad-digest", snapshot, sizeof(snapshot)) ==
           REAPER_REALIZATION_POST_VERIFY_FAILED);
    assert(context.value == 2U);

    context.invalid_digest = 0;
    context.restore_fails = 1;
    assert(reaper_realization_declare(&ledger, "feature.rollback-failure", 1U, &context) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_bind(&ledger, "feature.rollback-failure", &callbacks) ==
           REAPER_REALIZATION_OK);
    context.execution_fails = 1;
    assert(reaper_realization_run(&ledger, "feature.rollback-failure", snapshot, sizeof(snapshot)) ==
           REAPER_REALIZATION_ROLLBACK_FAILED);
    assert(reaper_realization_find(&ledger, "feature.rollback-failure")->state ==
           REAPER_REALIZATION_BLOCKED);
    assert(reaper_realization_seal(&ledger, verify_whole_ledger, &context, (char[65]){0}) ==
           REAPER_REALIZATION_INCOMPLETE);
}

static void global_verifier_cannot_publish_an_incomplete_ledger(void) {
    ReaperRealizationLedger ledger;
    TestContext context = {0, 0, 0, 0, 0, 1, 0};
    ReaperRealizationCallbacks callbacks = test_callbacks();
    uint8_t snapshot[sizeof(context.value)];
    char digest[REAPER_REALIZATION_DIGEST_HEX_SIZE];

    assert(reaper_realization_init(&ledger) == REAPER_REALIZATION_OK);
    assert(reaper_realization_declare(&ledger, "feature.global-check", 3U, &context) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_bind(&ledger, "feature.global-check", &callbacks) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_run(&ledger, "feature.global-check", snapshot, sizeof(snapshot)) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_seal(&ledger, verify_whole_ledger, &context, digest) ==
           REAPER_REALIZATION_GLOBAL_VERIFY_FAILED);
    assert(ledger.sealed == 0U);
    assert(reaper_realization_find(&ledger, "feature.global-check")->state ==
           REAPER_REALIZATION_VERIFIED);

    context.global_verification_fails = 0;
    assert(reaper_realization_seal(&ledger, verify_whole_ledger, &context, digest) ==
           REAPER_REALIZATION_OK);
}

static void invalid_ids_callbacks_and_snapshot_capacity_are_rejected(void) {
    ReaperRealizationLedger ledger;
    TestContext context = {0};
    ReaperRealizationCallbacks callbacks = test_callbacks();
    uint8_t snapshot[sizeof(context.value)];

    assert(reaper_realization_init(&ledger) == REAPER_REALIZATION_OK);
    assert(reaper_realization_declare(&ledger, "../escape", 1U, &context) ==
           REAPER_REALIZATION_INVALID_ARGUMENT);
    assert(reaper_realization_declare(&ledger, "feature.omega", 0U, &context) ==
           REAPER_REALIZATION_INVALID_ARGUMENT);
    assert(reaper_realization_declare(&ledger, "feature.omega", 1U, &context) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_declare(&ledger, "feature.omega", 1U, &context) ==
           REAPER_REALIZATION_DUPLICATE);

    callbacks.verify = NULL;
    assert(reaper_realization_bind(&ledger, "feature.omega", &callbacks) ==
           REAPER_REALIZATION_INVALID_ARGUMENT);
    callbacks = test_callbacks();
    assert(reaper_realization_bind(&ledger, "feature.missing", &callbacks) ==
           REAPER_REALIZATION_NOT_FOUND);
    assert(reaper_realization_bind(&ledger, "feature.omega", &callbacks) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_run(&ledger, "feature.omega", snapshot, 1U) ==
           REAPER_REALIZATION_SNAPSHOT_FAILED);
    assert(context.value == 0U);
}


static void evolution_policy_blocks_release_until_review_is_complete(void) {
    ReaperRealizationLedger ledger;
    TestContext context = {0};
    ReaperRealizationCallbacks callbacks = test_callbacks();
    ReaperEvolutionEvidence evidence = {
        .positive_tests = 1U,
        .negative_tests = 1U,
        .fuzz_cases = 1000U,
        .differential_cases = 100U,
        .specification_present = 1,
        .implementation_present = 1,
        .compatibility_checked = 1,
        .security_reviewed = 1,
        .rollback_available = 1,
        .performance_claimed = 0,
        .maintainer_approved = 0
    };
    ReaperRealizationEvolutionGate gate;
    uint8_t snapshot[sizeof(context.value)];
    char digest[REAPER_REALIZATION_DIGEST_HEX_SIZE];

    assert(reaper_realization_evolution_gate_init(&gate, &evidence, NULL) == 1);
    assert(reaper_realization_init(&ledger) == REAPER_REALIZATION_OK);
    assert(reaper_realization_declare(&ledger, "feature.policy-gated", 1U, &context) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_bind(&ledger, "feature.policy-gated", &callbacks) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_run(&ledger, "feature.policy-gated", snapshot, sizeof(snapshot)) ==
           REAPER_REALIZATION_OK);
    assert(reaper_realization_seal(
        &ledger, reaper_realization_evolution_gate_verify, &gate, digest) ==
        REAPER_REALIZATION_GLOBAL_VERIFY_FAILED);
    assert(ledger.sealed == 0U);
    assert(reaper_realization_find(&ledger, "feature.policy-gated")->state ==
           REAPER_REALIZATION_VERIFIED);

    gate.evidence.maintainer_approved = 1;
    assert(reaper_realization_seal(
        &ledger, reaper_realization_evolution_gate_verify, &gate, digest) ==
        REAPER_REALIZATION_OK);
    assert(ledger.sealed == 1U);
    assert(reaper_realization_find(&ledger, "feature.policy-gated")->state ==
           REAPER_REALIZATION_RELEASED);
}

int main(void) {
    declarations_are_not_implementations();
    verified_execution_is_released_only_after_global_seal();
    execution_failure_restores_the_complete_snapshot();
    post_verification_failure_restores_state();
    malformed_evidence_and_rollback_failure_fail_closed();
    global_verifier_cannot_publish_an_incomplete_ledger();
    invalid_ids_callbacks_and_snapshot_capacity_are_rejected();
    evolution_policy_blocks_release_until_review_is_complete();
    puts("Reaper realization kernel v1: 8 groups passed");
    return 0;
}
