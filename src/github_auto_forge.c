#include "reaper/github_auto_forge.h"

#include <ctype.h>
#include <string.h>

static int valid_flag(int value) {
    return value == 0 || value == 1;
}

static int valid_check_id(const char *value) {
    size_t index;
    if (value == NULL || value[0] == '\0') {
        return 0;
    }

    for (index = 0u; index < REAPER_GITHUB_FORGE_MAX_CHECK_ID; ++index) {
        const unsigned char ch = (unsigned char)value[index];
        if (ch == '\0') {
            return index > 0u;
        }
        if (!(isalnum(ch) || ch == '_' || ch == '-' || ch == '.')) {
            return 0;
        }
    }
    return 0;
}

static int duplicate_check_id(
    const ReaperGitHubForgeCheck *checks,
    size_t before,
    const char *id
) {
    size_t index;
    for (index = 0u; index < before; ++index) {
        if (valid_check_id(checks[index].id) && strcmp(checks[index].id, id) == 0) {
            return 1;
        }
    }
    return 0;
}

static void add_blocker(ReaperGitHubForgeSummary *summary, uint32_t blocker) {
    summary->blockers |= blocker;
}

static ReaperGitHubForgeDecision blocked_decision(uint32_t blocker) {
    ReaperGitHubForgeDecision decision;
    memset(&decision, 0, sizeof decision);
    decision.state = REAPER_GITHUB_FORGE_BLOCKED;
    decision.blockers = blocker;
    decision.summary.blockers = blocker;
    return decision;
}

ReaperGitHubForgeDecision reaper_github_auto_forge_evaluate(
    const ReaperGitHubForgeEvidence *evidence
) {
    ReaperGitHubForgeDecision decision;
    size_t index;

    memset(&decision, 0, sizeof decision);
    decision.state = REAPER_GITHUB_FORGE_BLOCKED;

    if (evidence == NULL) {
        return blocked_decision(REAPER_GITHUB_FORGE_BLOCK_INVALID_INPUT);
    }
    if (evidence->checks == NULL ||
        evidence->check_count == 0u ||
        evidence->check_count > REAPER_GITHUB_FORGE_MAX_CHECKS ||
        !valid_flag(evidence->ci_required) ||
        !valid_flag(evidence->ci_completed) ||
        !valid_flag(evidence->ci_passed) ||
        !valid_flag(evidence->patch_guard_passed) ||
        !valid_flag(evidence->secret_scan_passed) ||
        !valid_flag(evidence->rollback_available) ||
        !valid_flag(evidence->base_revision_verified) ||
        !valid_flag(evidence->final_revision_verified) ||
        !valid_flag(evidence->trusted_maintainer_approval)) {
        add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_INVALID_INPUT);
    }
    if (!valid_flag(evidence->trusted_maintainer_approval)) {
        add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_HUMAN_APPROVAL_INVALID);
    }

    if (evidence->checks == NULL || evidence->check_count == 0u) {
        add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_NO_CHECKS);
    } else if (evidence->check_count <= REAPER_GITHUB_FORGE_MAX_CHECKS) {
        for (index = 0u; index < evidence->check_count; ++index) {
            const ReaperGitHubForgeCheck *check = &evidence->checks[index];
            int valid_status = 1;

            ++decision.summary.total;
            if (!valid_check_id(check->id) || !valid_flag(check->required)) {
                add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_INVALID_INPUT);
                continue;
            }
            if (duplicate_check_id(evidence->checks, index, check->id)) {
                add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_DUPLICATE_CHECK_ID);
            }
            if (check->required) {
                ++decision.summary.required;
            }

            switch (check->status) {
            case REAPER_GITHUB_FORGE_CHECK_PASSED:
                ++decision.summary.passed;
                break;
            case REAPER_GITHUB_FORGE_CHECK_FAILED:
                ++decision.summary.failed;
                if (check->required) {
                    add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_FAILED);
                }
                break;
            case REAPER_GITHUB_FORGE_CHECK_SKIPPED:
                if (check->required) {
                    ++decision.summary.skipped_required;
                    add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_SKIPPED);
                } else {
                    ++decision.summary.skipped_optional;
                }
                break;
            case REAPER_GITHUB_FORGE_CHECK_NOT_AVAILABLE:
                if (check->required) {
                    ++decision.summary.unavailable_required;
                    add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_UNAVAILABLE);
                } else {
                    ++decision.summary.unavailable_optional;
                }
                break;
            case REAPER_GITHUB_FORGE_CHECK_TIMED_OUT:
                ++decision.summary.timed_out;
                if (check->required) {
                    add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_TIMEOUT);
                }
                break;
            case REAPER_GITHUB_FORGE_CHECK_INFRASTRUCTURE_ERROR:
                ++decision.summary.infrastructure_error;
                if (check->required) {
                    add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_INFRASTRUCTURE);
                }
                break;
            case REAPER_GITHUB_FORGE_CHECK_UNKNOWN:
            default:
                ++decision.summary.unknown;
                valid_status = 0;
                add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_UNKNOWN_CHECK_STATE);
                break;
            }

            if (!valid_status) {
                add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_INVALID_INPUT);
            }
        }
    }

    if (decision.summary.required == 0u) {
        add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_NO_REQUIRED_CHECKS);
    }

    if (evidence->ci_required) {
        if (!evidence->ci_completed) {
            add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_CI_PENDING);
        } else if (!evidence->ci_passed) {
            add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_CI_FAILED);
        }
    }
    if (!evidence->patch_guard_passed) {
        add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_PATCH_GUARD);
    }
    if (!evidence->secret_scan_passed) {
        add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_SECRET_SCAN);
    }
    if (!evidence->rollback_available) {
        add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_ROLLBACK_UNAVAILABLE);
    }
    if (!evidence->base_revision_verified) {
        add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_BASE_REVISION);
    }
    if (!evidence->final_revision_verified) {
        add_blocker(&decision.summary, REAPER_GITHUB_FORGE_BLOCK_FINAL_REVISION);
    }

    decision.blockers = decision.summary.blockers;
    if (decision.blockers != 0u) {
        decision.state = REAPER_GITHUB_FORGE_BLOCKED;
    } else if (!evidence->trusted_maintainer_approval) {
        decision.state = REAPER_GITHUB_FORGE_REVIEW_REQUIRED;
    } else {
        decision.state = REAPER_GITHUB_FORGE_READY_FOR_MANUAL_PROMOTION;
    }
    return decision;
}

const char *reaper_github_auto_forge_gate_state_name(ReaperGitHubForgeGateState state) {
    switch (state) {
    case REAPER_GITHUB_FORGE_BLOCKED:
        return "blocked";
    case REAPER_GITHUB_FORGE_REVIEW_REQUIRED:
        return "review-required";
    case REAPER_GITHUB_FORGE_READY_FOR_MANUAL_PROMOTION:
        return "ready-for-manual-promotion";
    default:
        return "invalid-state";
    }
}
