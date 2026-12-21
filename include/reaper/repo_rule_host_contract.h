#ifndef REAPER_REPO_RULE_HOST_CONTRACT_H
#define REAPER_REPO_RULE_HOST_CONTRACT_H

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_REPO_RULE_GITHUB_SCHEMA "reaper.repo-rule.github-pr.v1"
#define REAPER_REPO_RULE_MAX_PATH_BYTES 1024U
#define REAPER_REPO_RULE_MAX_TITLE_BYTES 256U
#define REAPER_REPO_RULE_MAX_CHANGES 4096U
#define REAPER_REPO_RULE_MAX_FILES 10000U
#define REAPER_REPO_RULE_MAX_FILE_BYTES (512U * 1024U)
#define REAPER_REPO_RULE_MAX_TOTAL_BYTES (16U * 1024U * 1024U)

typedef struct {
    const char *path;
    const void *content;
    size_t content_bytes;
    bool deleted;
    bool target_is_binary;
    bool target_is_symlink;
    bool parent_path_contains_symlink;
} ReaperRepoRuleHostChange;

typedef struct {
    const char *schema;
    const char *repository;
    const char *base_sha;
    const char *base_branch;
    const char *head_branch;
    const char *title;
    const ReaperRepoRuleHostChange *changes;
    size_t change_count;
    size_t snapshot_file_count;
    size_t max_files;
    size_t max_file_bytes;
    size_t max_total_bytes;
    size_t max_changes;
    bool force_push;
} ReaperRepoRuleGithubRequest;

typedef enum {
    REAPER_REPO_RULE_HOST_OK = 0,
    REAPER_REPO_RULE_HOST_INVALID_ARGUMENT,
    REAPER_REPO_RULE_HOST_INVALID_SCHEMA,
    REAPER_REPO_RULE_HOST_INVALID_REPOSITORY,
    REAPER_REPO_RULE_HOST_INVALID_BASE_SHA,
    REAPER_REPO_RULE_HOST_INVALID_BRANCH,
    REAPER_REPO_RULE_HOST_INVALID_TITLE,
    REAPER_REPO_RULE_HOST_FORCE_PUSH_FORBIDDEN,
    REAPER_REPO_RULE_HOST_INVALID_BUDGET,
    REAPER_REPO_RULE_HOST_LIMIT_EXCEEDED,
    REAPER_REPO_RULE_HOST_INVALID_PATH,
    REAPER_REPO_RULE_HOST_PROTECTED_PATH,
    REAPER_REPO_RULE_HOST_UNSAFE_TARGET,
    REAPER_REPO_RULE_HOST_INVALID_CONTENT,
    REAPER_REPO_RULE_HOST_DUPLICATE_PATH
} ReaperRepoRuleHostStatus;

/*
 * Validate the typed form of a Reaper GitHub-PR request before any privileged
 * host operation. Every string must be NUL-terminated and remain alive for the
 * duration of the call. The caller supplies authoritative target-type and
 * symlink-component metadata obtained from its own repository snapshot.
 *
 * On a change-specific error, invalid_change_index receives that change's
 * zero-based index. For request-level errors it receives SIZE_MAX.
 * This function performs no I/O, Git operation, network request or mutation.
 */
ReaperRepoRuleHostStatus reaper_repo_rule_github_request_validate(
    const ReaperRepoRuleGithubRequest *request,
    size_t *invalid_change_index
);

const char *reaper_repo_rule_host_status_name(ReaperRepoRuleHostStatus status);

#ifdef __cplusplus
}
#endif

#endif
