#ifndef REAPER_GITHUB_AUTO_FORGE_H
#define REAPER_GITHUB_AUTO_FORGE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_GITHUB_FORGE_MAX_CHECKS 128u
#define REAPER_GITHUB_FORGE_MAX_CHECK_ID 96u

typedef enum {
    REAPER_GITHUB_FORGE_CHECK_PASSED = 0,
    REAPER_GITHUB_FORGE_CHECK_FAILED,
    REAPER_GITHUB_FORGE_CHECK_SKIPPED,
    REAPER_GITHUB_FORGE_CHECK_NOT_AVAILABLE,
    REAPER_GITHUB_FORGE_CHECK_TIMED_OUT,
    REAPER_GITHUB_FORGE_CHECK_INFRASTRUCTURE_ERROR,
    REAPER_GITHUB_FORGE_CHECK_UNKNOWN
} ReaperGitHubForgeCheckStatus;

typedef struct {
    const char *id;
    ReaperGitHubForgeCheckStatus status;
    int required;
} ReaperGitHubForgeCheck;

enum {
    REAPER_GITHUB_FORGE_BLOCK_INVALID_INPUT                = UINT32_C(1) << 0,
    REAPER_GITHUB_FORGE_BLOCK_NO_CHECKS                    = UINT32_C(1) << 1,
    REAPER_GITHUB_FORGE_BLOCK_DUPLICATE_CHECK_ID           = UINT32_C(1) << 2,
    REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_FAILED        = UINT32_C(1) << 3,
    REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_SKIPPED       = UINT32_C(1) << 4,
    REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_UNAVAILABLE   = UINT32_C(1) << 5,
    REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_TIMEOUT       = UINT32_C(1) << 6,
    REAPER_GITHUB_FORGE_BLOCK_REQUIRED_CHECK_INFRASTRUCTURE= UINT32_C(1) << 7,
    REAPER_GITHUB_FORGE_BLOCK_UNKNOWN_CHECK_STATE           = UINT32_C(1) << 8,
    REAPER_GITHUB_FORGE_BLOCK_CI_PENDING                   = UINT32_C(1) << 9,
    REAPER_GITHUB_FORGE_BLOCK_CI_FAILED                    = UINT32_C(1) << 10,
    REAPER_GITHUB_FORGE_BLOCK_PATCH_GUARD                  = UINT32_C(1) << 11,
    REAPER_GITHUB_FORGE_BLOCK_SECRET_SCAN                  = UINT32_C(1) << 12,
    REAPER_GITHUB_FORGE_BLOCK_ROLLBACK_UNAVAILABLE         = UINT32_C(1) << 13,
    REAPER_GITHUB_FORGE_BLOCK_BASE_REVISION                = UINT32_C(1) << 14,
    REAPER_GITHUB_FORGE_BLOCK_FINAL_REVISION               = UINT32_C(1) << 15,
    REAPER_GITHUB_FORGE_BLOCK_HUMAN_APPROVAL_INVALID       = UINT32_C(1) << 16,
    REAPER_GITHUB_FORGE_BLOCK_NO_REQUIRED_CHECKS           = UINT32_C(1) << 17
};

typedef struct {
    size_t total;
    size_t required;
    size_t passed;
    size_t failed;
    size_t skipped_optional;
    size_t skipped_required;
    size_t unavailable_optional;
    size_t unavailable_required;
    size_t timed_out;
    size_t infrastructure_error;
    size_t unknown;
    uint32_t blockers;
} ReaperGitHubForgeSummary;

typedef enum {
    REAPER_GITHUB_FORGE_BLOCKED = 0,
    REAPER_GITHUB_FORGE_REVIEW_REQUIRED,
    REAPER_GITHUB_FORGE_READY_FOR_MANUAL_PROMOTION
} ReaperGitHubForgeGateState;

typedef struct {
    const ReaperGitHubForgeCheck *checks;
    size_t check_count;
    int ci_required;
    int ci_completed;
    int ci_passed;
    int patch_guard_passed;
    int secret_scan_passed;
    int rollback_available;
    int base_revision_verified;
    int final_revision_verified;
    int trusted_maintainer_approval;
} ReaperGitHubForgeEvidence;

typedef struct {
    ReaperGitHubForgeGateState state;
    ReaperGitHubForgeSummary summary;
    uint32_t blockers;
} ReaperGitHubForgeDecision;

/*
 * Pure fail-closed evaluator. It performs no GitHub, filesystem, process,
 * network, shell, merge or source-write operation. A ready result means only
 * that a separately authorized human promotion may be considered.
 */
ReaperGitHubForgeDecision reaper_github_auto_forge_evaluate(
    const ReaperGitHubForgeEvidence *evidence
);

const char *reaper_github_auto_forge_gate_state_name(ReaperGitHubForgeGateState state);

#ifdef __cplusplus
}
#endif

#endif
