#include "reaper/github_auto_forge.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static ReaperGitHubForgeEvidence complete_evidence(
    const ReaperGitHubForgeCheck *checks,
    size_t check_count
) {
    ReaperGitHubForgeEvidence evidence = {
        checks, check_count, 1, 1, 1, 1, 1, 1, 1, 1, 0
    };
    return evidence;
}

static void green_checks_require_human_approval(void) {
    const ReaperGitHubForgeCheck checks[] = {
        {"syntax", REAPER_GITHUB_FORGE_CHECK_PASSED, 1},
        {"unit", REAPER_GITHUB_FORGE_CHECK_PASSED, 1},
        {"optional-docs", REAPER_GITHUB_FORGE_CHECK_SKIPPED, 0}
    };
    ReaperGitHubForgeEvidence evidence = complete_evidence(checks, 3u);
    ReaperGitHubForgeDecision decision = reaper_github_auto_forge_evaluate(&evidence);

    assert(decision.state == REAPER_GITHUB_FORGE_REVIEW_REQUIRED);
    assert(decision.blockers == 0u);
    assert(decision.summary.passed == 2u);
    assert(decision.summary.skipped_optional == 1u);

    evidence.trusted_maintainer_approval = 1;
    decision = reaper_github_auto_forge_evaluate(&evidence);
    assert(decision.state == REAPER_GITHUB_FORGE_READY_FOR_MANUAL_PROMOTION);
    assert(strcmp(reaper_github_auto_forge_gate_state_name(decision.state),
                  "ready-for-manual-promotion") == 0);
}

static void required_fail_skip_unavailable_and_timeout_block(void) {
    const ReaperGitHubForgeCheck checks[] = {
        {"unit", REAPER_GITHUB_FORGE_CHECK_FAILED, 1},
        {"integration", REAPER_GITHUB_FORGE_CHECK_SKIPPED, 1},
        {"native", REAPER_GITHUB_FORGE_CHECK_NOT_AVAILABLE, 1},
        {"slow", REAPER_GITHUB_FORGE_CHECK_TIMED_OUT, 1}
    };
    ReaperGitHubForgeEvidence evidence = complete_evidence(checks, 4u);
    evidence.trusted_maintainer_approval = 1;
    {
        ReaperGitHubForgeDecision decision = reaper_github_auto_forge_evaluate(&evidence);
        assert(decision.state == REAPER_GITHUB_FORGE_BLOCKED);
        assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_FAILED) != 0u);
        assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_SKIPPED) != 0u);
        assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_UNAVAILABLE) != 0u);
        assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_TIMEOUT) != 0u);
    }
}

static void infrastructure_and_unknown_states_fail_closed(void) {
    const ReaperGitHubForgeCheck checks[] = {
        {"builder", REAPER_GITHUB_FORGE_CHECK_INFRASTRUCTURE_ERROR, 1},
        {"mystery", (ReaperGitHubForgeCheckStatus)99, 1}
    };
    ReaperGitHubForgeEvidence evidence = complete_evidence(checks, 2u);
    ReaperGitHubForgeDecision decision = reaper_github_auto_forge_evaluate(&evidence);
    assert(decision.state == REAPER_GITHUB_FORGE_BLOCKED);
    assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_INFRASTRUCTURE) != 0u);
    assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_UNKNOWN_CHECK_STATE) != 0u);
}

static void ci_security_revision_and_rollback_are_mandatory(void) {
    const ReaperGitHubForgeCheck checks[] = {
        {"syntax", REAPER_GITHUB_FORGE_CHECK_PASSED, 1}
    };
    ReaperGitHubForgeEvidence evidence = complete_evidence(checks, 1u);
    evidence.ci_completed = 0;
    evidence.patch_guard_passed = 0;
    evidence.secret_scan_passed = 0;
    evidence.rollback_available = 0;
    evidence.base_revision_verified = 0;
    evidence.final_revision_verified = 0;
    {
        ReaperGitHubForgeDecision decision = reaper_github_auto_forge_evaluate(&evidence);
        assert(decision.state == REAPER_GITHUB_FORGE_BLOCKED);
        assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_CI_PENDING) != 0u);
        assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_PATCH_GUARD) != 0u);
        assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_SECRET_SCAN) != 0u);
        assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_ROLLBACK_UNAVAILABLE) != 0u);
        assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_BASE_REVISION) != 0u);
        assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_FINAL_REVISION) != 0u);
    }
}

static void all_optional_checks_cannot_release(void) {
    const ReaperGitHubForgeCheck checks[] = {
        {"optional-lint", REAPER_GITHUB_FORGE_CHECK_PASSED, 0},
        {"optional-docs", REAPER_GITHUB_FORGE_CHECK_SKIPPED, 0}
    };
    ReaperGitHubForgeEvidence evidence = complete_evidence(checks, 2u);
    evidence.trusted_maintainer_approval = 1;
    {
        ReaperGitHubForgeDecision decision = reaper_github_auto_forge_evaluate(&evidence);
        assert(decision.state == REAPER_GITHUB_FORGE_BLOCKED);
        assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_NO_REQUIRED_CHECKS) != 0u);
    }
}

static void empty_and_invalid_inputs_fail_closed(void) {
    ReaperGitHubForgeDecision decision = reaper_github_auto_forge_evaluate(NULL);
    assert(decision.state == REAPER_GITHUB_FORGE_BLOCKED);
    assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_INVALID_INPUT) != 0u);

    {
        ReaperGitHubForgeEvidence evidence = complete_evidence(NULL, 0u);
        decision = reaper_github_auto_forge_evaluate(&evidence);
        assert(decision.state == REAPER_GITHUB_FORGE_BLOCKED);
        assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_NO_CHECKS) != 0u);
    }

    {
        const ReaperGitHubForgeCheck duplicate[] = {
            {"unit", REAPER_GITHUB_FORGE_CHECK_PASSED, 1},
            {"unit", REAPER_GITHUB_FORGE_CHECK_PASSED, 1}
        };
        ReaperGitHubForgeEvidence evidence = complete_evidence(duplicate, 2u);
        decision = reaper_github_auto_forge_evaluate(&evidence);
        assert((decision.blockers & REAPER_GITHUB_FORGE_BLOCK_DUPLICATE_CHECK_ID) != 0u);
    }
}

int main(void) {
    green_checks_require_human_approval();
    required_fail_skip_unavailable_and_timeout_block();
    infrastructure_and_unknown_states_fail_closed();
    ci_security_revision_and_rollback_are_mandatory();
    all_optional_checks_cannot_release();
    empty_and_invalid_inputs_fail_closed();
    puts("native GitHub Auto-Forge gate tests: 6 groups passed");
    return 0;
}
