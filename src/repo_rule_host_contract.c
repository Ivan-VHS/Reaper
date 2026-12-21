#include "reaper/repo_rule_host_contract.h"

#include <stdint.h>
#include <string.h>

static bool ascii_component_char(unsigned char value)
{
    return (value >= (unsigned char)'A' && value <= (unsigned char)'Z') ||
           (value >= (unsigned char)'a' && value <= (unsigned char)'z') ||
           (value >= (unsigned char)'0' && value <= (unsigned char)'9') ||
           value == (unsigned char)'.' ||
           value == (unsigned char)'_' ||
           value == (unsigned char)'-';
}

static bool valid_component(const char *value, size_t length)
{
    if (value == NULL || length == 0U || length > 100U) {
        return false;
    }
    if ((length == 1U && value[0] == '.') ||
        (length == 2U && value[0] == '.' && value[1] == '.')) {
        return false;
    }
    for (size_t i = 0U; i < length; ++i) {
        if (!ascii_component_char((unsigned char)value[i])) {
            return false;
        }
    }
    return true;
}

static bool valid_repository(const char *value)
{
    const char *separator;
    if (value == NULL) {
        return false;
    }
    separator = strchr(value, '/');
    if (separator == NULL || strchr(separator + 1, '/') != NULL) {
        return false;
    }
    return valid_component(value, (size_t)(separator - value)) &&
           valid_component(separator + 1, strlen(separator + 1));
}

static bool valid_sha1(const char *value)
{
    if (value == NULL || strlen(value) != 40U) {
        return false;
    }
    for (size_t i = 0U; i < 40U; ++i) {
        const unsigned char ch = (unsigned char)value[i];
        const bool digit = ch >= (unsigned char)'0' && ch <= (unsigned char)'9';
        const bool lower = ch >= (unsigned char)'a' && ch <= (unsigned char)'f';
        const bool upper = ch >= (unsigned char)'A' && ch <= (unsigned char)'F';
        if (!digit && !lower && !upper) {
            return false;
        }
    }
    return true;
}

static bool safe_relative_path(const char *path)
{
    const char *segment;
    size_t length;
    if (path == NULL) {
        return false;
    }
    length = strlen(path);
    if (length == 0U || length > REAPER_REPO_RULE_MAX_PATH_BYTES ||
        path[0] == '/' || path[0] == '\\') {
        return false;
    }

    segment = path;
    for (const char *cursor = path;; ++cursor) {
        const unsigned char ch = (unsigned char)*cursor;
        if (ch == (unsigned char)'\\' || ch == (unsigned char)':' ||
            (ch != 0U && (ch < 0x20U || ch == 0x7fU))) {
            return false;
        }
        if (ch == (unsigned char)'/' || ch == 0U) {
            const size_t segment_length = (size_t)(cursor - segment);
            if (segment_length == 0U ||
                (segment_length == 1U && segment[0] == '.') ||
                (segment_length == 2U && segment[0] == '.' && segment[1] == '.') ||
                (segment_length == 4U && memcmp(segment, ".git", 4U) == 0)) {
                return false;
            }
            if (ch == 0U) {
                break;
            }
            segment = cursor + 1;
        }
    }
    return true;
}

static bool begins_with(const char *value, const char *prefix)
{
    const size_t prefix_length = strlen(prefix);
    return value != NULL && strncmp(value, prefix, prefix_length) == 0;
}

static bool protected_delete_path(const char *path)
{
    return strcmp(path, "README.md") == 0 ||
           strcmp(path, "LICENSE") == 0 ||
           strcmp(path, "LICENSE.txt") == 0 ||
           strcmp(path, "SECURITY.md") == 0 ||
           strcmp(path, "CODE_OF_CONDUCT.md") == 0 ||
           strcmp(path, "CONTRIBUTING.md") == 0 ||
           strcmp(path, "CODEOWNERS") == 0 ||
           strcmp(path, ".github/CODEOWNERS") == 0 ||
           begins_with(path, ".github/workflows/");
}

static bool valid_title(const char *title)
{
    const size_t length = title != NULL ? strlen(title) : 0U;
    if (length == 0U || length > REAPER_REPO_RULE_MAX_TITLE_BYTES) {
        return false;
    }
    for (size_t i = 0U; i < length; ++i) {
        const unsigned char ch = (unsigned char)title[i];
        if (ch < 0x20U || ch == 0x7fU) {
            return false;
        }
    }
    return true;
}

static ReaperRepoRuleHostStatus reject(
    ReaperRepoRuleHostStatus status,
    size_t change_index,
    size_t *invalid_change_index)
{
    if (invalid_change_index != NULL) {
        *invalid_change_index = change_index;
    }
    return status;
}

ReaperRepoRuleHostStatus reaper_repo_rule_github_request_validate(
    const ReaperRepoRuleGithubRequest *request,
    size_t *invalid_change_index)
{
    size_t total_bytes = 0U;

    if (invalid_change_index != NULL) {
        *invalid_change_index = SIZE_MAX;
    }
    if (request == NULL) {
        return REAPER_REPO_RULE_HOST_INVALID_ARGUMENT;
    }
    if (request->schema == NULL ||
        strcmp(request->schema, REAPER_REPO_RULE_GITHUB_SCHEMA) != 0) {
        return REAPER_REPO_RULE_HOST_INVALID_SCHEMA;
    }
    if (!valid_repository(request->repository)) {
        return REAPER_REPO_RULE_HOST_INVALID_REPOSITORY;
    }
    if (!valid_sha1(request->base_sha)) {
        return REAPER_REPO_RULE_HOST_INVALID_BASE_SHA;
    }
    if (!safe_relative_path(request->base_branch) ||
        request->head_branch == NULL ||
        !begins_with(request->head_branch, "rpr/") ||
        !safe_relative_path(request->head_branch)) {
        return REAPER_REPO_RULE_HOST_INVALID_BRANCH;
    }
    if (!valid_title(request->title)) {
        return REAPER_REPO_RULE_HOST_INVALID_TITLE;
    }
    if (request->force_push) {
        return REAPER_REPO_RULE_HOST_FORCE_PUSH_FORBIDDEN;
    }
    if (request->max_files == 0U ||
        request->max_files > REAPER_REPO_RULE_MAX_FILES ||
        request->max_file_bytes == 0U ||
        request->max_file_bytes > REAPER_REPO_RULE_MAX_FILE_BYTES ||
        request->max_total_bytes == 0U ||
        request->max_total_bytes > REAPER_REPO_RULE_MAX_TOTAL_BYTES ||
        request->max_changes == 0U ||
        request->max_changes > REAPER_REPO_RULE_MAX_CHANGES) {
        return REAPER_REPO_RULE_HOST_INVALID_BUDGET;
    }
    if (request->snapshot_file_count > request->max_files ||
        request->change_count > request->max_changes ||
        (request->change_count != 0U && request->changes == NULL)) {
        return REAPER_REPO_RULE_HOST_LIMIT_EXCEEDED;
    }

    for (size_t i = 0U; i < request->change_count; ++i) {
        const ReaperRepoRuleHostChange *change = &request->changes[i];
        if (!safe_relative_path(change->path)) {
            return reject(REAPER_REPO_RULE_HOST_INVALID_PATH, i,
                          invalid_change_index);
        }
        if (change->target_is_binary || change->target_is_symlink ||
            change->parent_path_contains_symlink) {
            return reject(REAPER_REPO_RULE_HOST_UNSAFE_TARGET, i,
                          invalid_change_index);
        }
        if (change->deleted && protected_delete_path(change->path)) {
            return reject(REAPER_REPO_RULE_HOST_PROTECTED_PATH, i,
                          invalid_change_index);
        }
        if ((change->deleted && change->content_bytes != 0U) ||
            (!change->deleted && change->content_bytes != 0U &&
             change->content == NULL)) {
            return reject(REAPER_REPO_RULE_HOST_INVALID_CONTENT, i,
                          invalid_change_index);
        }
        if (change->content_bytes > request->max_file_bytes ||
            change->content_bytes > request->max_total_bytes - total_bytes) {
            return reject(REAPER_REPO_RULE_HOST_LIMIT_EXCEEDED, i,
                          invalid_change_index);
        }
        total_bytes += change->content_bytes;
        for (size_t j = 0U; j < i; ++j) {
            if (strcmp(change->path, request->changes[j].path) == 0) {
                return reject(REAPER_REPO_RULE_HOST_DUPLICATE_PATH, i,
                              invalid_change_index);
            }
        }
    }
    return REAPER_REPO_RULE_HOST_OK;
}

const char *reaper_repo_rule_host_status_name(ReaperRepoRuleHostStatus status)
{
    switch (status) {
    case REAPER_REPO_RULE_HOST_OK: return "ok";
    case REAPER_REPO_RULE_HOST_INVALID_ARGUMENT: return "invalid-argument";
    case REAPER_REPO_RULE_HOST_INVALID_SCHEMA: return "invalid-schema";
    case REAPER_REPO_RULE_HOST_INVALID_REPOSITORY: return "invalid-repository";
    case REAPER_REPO_RULE_HOST_INVALID_BASE_SHA: return "invalid-base-sha";
    case REAPER_REPO_RULE_HOST_INVALID_BRANCH: return "invalid-branch";
    case REAPER_REPO_RULE_HOST_INVALID_TITLE: return "invalid-title";
    case REAPER_REPO_RULE_HOST_FORCE_PUSH_FORBIDDEN: return "force-push-forbidden";
    case REAPER_REPO_RULE_HOST_INVALID_BUDGET: return "invalid-budget";
    case REAPER_REPO_RULE_HOST_LIMIT_EXCEEDED: return "limit-exceeded";
    case REAPER_REPO_RULE_HOST_INVALID_PATH: return "invalid-path";
    case REAPER_REPO_RULE_HOST_PROTECTED_PATH: return "protected-path";
    case REAPER_REPO_RULE_HOST_UNSAFE_TARGET: return "unsafe-target";
    case REAPER_REPO_RULE_HOST_INVALID_CONTENT: return "invalid-content";
    case REAPER_REPO_RULE_HOST_DUPLICATE_PATH: return "duplicate-path";
    }
    return "unknown";
}
