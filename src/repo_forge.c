#include "reaper/repo_forge.h"

#include <limits.h>
#include <string.h>

static const RepoForgeApp APPS[] = {
    {"atlas", "Reaper", REPO_FORGE_ACTIONS_PER_APP, REPO_FORGE_FORMS_PER_APP},
    {"docs-doctor", "Reaper", REPO_FORGE_ACTIONS_PER_APP, REPO_FORGE_FORMS_PER_APP},
    {"proofbench", "Reaper", REPO_FORGE_ACTIONS_PER_APP, REPO_FORGE_FORMS_PER_APP},
    {"pathway", "Reaper", REPO_FORGE_ACTIONS_PER_APP, REPO_FORGE_FORMS_PER_APP},
    {"release-bench", "Reaper", REPO_FORGE_ACTIONS_PER_APP, REPO_FORGE_FORMS_PER_APP}
};

uint32_t repo_forge_abi_version(void) {
    return REPO_FORGE_ABI_VERSION;
}

size_t repo_forge_app_count(void) {
    return sizeof APPS / sizeof APPS[0];
}

const RepoForgeApp *repo_forge_app_at(size_t index) {
    return index < repo_forge_app_count() ? &APPS[index] : NULL;
}

const RepoForgeApp *repo_forge_app_find(const char *app_id) {
    size_t index;
    if (app_id == NULL || app_id[0] == '\0') return NULL;
    for (index = 0U; index < repo_forge_app_count(); ++index) {
        if (strcmp(APPS[index].id, app_id) == 0) return &APPS[index];
    }
    return NULL;
}

RepoForgeStatus repo_forge_registry_validate(void) {
    size_t index;
    if (repo_forge_app_count() != REPO_FORGE_APP_COUNT) return REPO_FORGE_NOT_FOUND;
    for (index = 0U; index < repo_forge_app_count(); ++index) {
        const RepoForgeApp *app = &APPS[index];
        if (app->id == NULL || app->id[0] == '\0' || app->language == NULL ||
            strcmp(app->language, "Reaper") != 0 ||
            app->action_count != REPO_FORGE_ACTIONS_PER_APP ||
            app->form_count != REPO_FORGE_FORMS_PER_APP) {
            return REPO_FORGE_NOT_FOUND;
        }
    }
    return REPO_FORGE_OK;
}

static RepoForgeStatus parse_component(const char **cursor, uint32_t *value) {
    uint32_t result = 0U;
    const char *start;
    if (cursor == NULL || *cursor == NULL || value == NULL) return REPO_FORGE_INVALID_ARGUMENT;
    start = *cursor;
    if (start[0] < '0' || start[0] > '9') return REPO_FORGE_INVALID_VERSION;
    if (start[0] == '0' && start[1] >= '0' && start[1] <= '9') return REPO_FORGE_INVALID_VERSION;
    while (**cursor >= '0' && **cursor <= '9') {
        uint32_t digit = (uint32_t)(**cursor - '0');
        if (result > (UINT32_MAX - digit) / 10U) return REPO_FORGE_INVALID_VERSION;
        result = result * 10U + digit;
        ++(*cursor);
    }
    if (*cursor == start) return REPO_FORGE_INVALID_VERSION;
    *value = result;
    return REPO_FORGE_OK;
}

RepoForgeStatus repo_forge_semver_parse(const char *text, RepoForgeSemVer *out) {
    const char *cursor;
    RepoForgeSemVer parsed = {0U, 0U, 0U};
    RepoForgeStatus status;
    if (text == NULL || out == NULL) return REPO_FORGE_INVALID_ARGUMENT;
    cursor = text;
    status = parse_component(&cursor, &parsed.major);
    if (status != REPO_FORGE_OK || *cursor++ != '.') return REPO_FORGE_INVALID_VERSION;
    status = parse_component(&cursor, &parsed.minor);
    if (status != REPO_FORGE_OK || *cursor++ != '.') return REPO_FORGE_INVALID_VERSION;
    status = parse_component(&cursor, &parsed.patch);
    if (status != REPO_FORGE_OK || *cursor != '\0') return REPO_FORGE_INVALID_VERSION;
    *out = parsed;
    return REPO_FORGE_OK;
}

RepoForgeStatus repo_forge_semver_compare(const char *left, const char *right, int *ordering) {
    RepoForgeSemVer a, b;
    RepoForgeStatus status;
    int result = 0;
    if (ordering == NULL) return REPO_FORGE_INVALID_ARGUMENT;
    *ordering = 0;
    status = repo_forge_semver_parse(left, &a);
    if (status != REPO_FORGE_OK) return status;
    status = repo_forge_semver_parse(right, &b);
    if (status != REPO_FORGE_OK) return status;
    if (a.major != b.major) result = a.major > b.major ? 1 : -1;
    else if (a.minor != b.minor) result = a.minor > b.minor ? 1 : -1;
    else if (a.patch != b.patch) result = a.patch > b.patch ? 1 : -1;
    *ordering = result;
    return REPO_FORGE_OK;
}

int repo_forge_release_ready(size_t required_checks, size_t passed_checks, const char *version) {
    RepoForgeSemVer parsed;
    return required_checks > 0U && passed_checks == required_checks &&
           repo_forge_semver_parse(version, &parsed) == REPO_FORGE_OK;
}
