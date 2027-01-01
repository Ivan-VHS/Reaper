#ifndef REAPER_REPO_FORGE_H
#define REAPER_REPO_FORGE_H

#include <stddef.h>
#include <stdint.h>

#define REPO_FORGE_ABI_VERSION UINT32_C(1)
#define REPO_FORGE_APP_COUNT ((size_t)5U)
#define REPO_FORGE_ACTIONS_PER_APP ((size_t)24U)
#define REPO_FORGE_FORMS_PER_APP ((size_t)24U)
#define REPO_FORGE_ACTION_COUNT ((size_t)120U)
#define REPO_FORGE_FORM_COUNT ((size_t)120U)

typedef enum {
    REPO_FORGE_OK = 0,
    REPO_FORGE_INVALID_ARGUMENT = 1,
    REPO_FORGE_NOT_FOUND = 2,
    REPO_FORGE_INVALID_VERSION = 3
} RepoForgeStatus;

typedef struct {
    const char *id;
    const char *language;
    size_t action_count;
    size_t form_count;
} RepoForgeApp;

typedef struct {
    uint32_t major;
    uint32_t minor;
    uint32_t patch;
} RepoForgeSemVer;

uint32_t repo_forge_abi_version(void);
size_t repo_forge_app_count(void);
const RepoForgeApp *repo_forge_app_at(size_t index);
const RepoForgeApp *repo_forge_app_find(const char *app_id);
RepoForgeStatus repo_forge_registry_validate(void);
RepoForgeStatus repo_forge_semver_parse(const char *text, RepoForgeSemVer *out);
RepoForgeStatus repo_forge_semver_compare(const char *left, const char *right, int *ordering);
int repo_forge_release_ready(size_t required_checks, size_t passed_checks, const char *version);

#endif
