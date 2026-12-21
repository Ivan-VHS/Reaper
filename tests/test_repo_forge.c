#include "reaper/repo_forge.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void registry_is_complete(void) {
    static const char *const ids[] = {"atlas", "docs-doctor", "proofbench", "pathway", "release-bench"};
    size_t index;
    assert(repo_forge_abi_version() == REPO_FORGE_ABI_VERSION);
    assert(repo_forge_registry_validate() == REPO_FORGE_OK);
    assert(repo_forge_app_count() == 5U);
    for (index = 0U; index < repo_forge_app_count(); ++index) {
        const RepoForgeApp *app = repo_forge_app_at(index);
        assert(app != NULL);
        assert(strcmp(app->id, ids[index]) == 0);
        assert(app->action_count == 24U);
        assert(app->form_count == 24U);
    }
    assert(repo_forge_app_at(5U) == NULL);
    assert(repo_forge_app_find("missing") == NULL);
    assert(repo_forge_app_find("pathway") != NULL);
}

static void semver_parsing_is_strict(void) {
    RepoForgeSemVer parsed;
    assert(repo_forge_semver_parse("1.2.3", &parsed) == REPO_FORGE_OK);
    assert(parsed.major == 1U && parsed.minor == 2U && parsed.patch == 3U);
    assert(repo_forge_semver_parse("01.2.3", &parsed) == REPO_FORGE_INVALID_VERSION);
    assert(repo_forge_semver_parse("1.2", &parsed) == REPO_FORGE_INVALID_VERSION);
    assert(repo_forge_semver_parse("1.2.3-rc.1", &parsed) == REPO_FORGE_INVALID_VERSION);
    assert(repo_forge_semver_parse("4294967296.0.0", &parsed) == REPO_FORGE_INVALID_VERSION);
    assert(repo_forge_semver_parse(NULL, &parsed) == REPO_FORGE_INVALID_ARGUMENT);
}

static void semver_comparison_is_numeric(void) {
    int ordering = 9;
    assert(repo_forge_semver_compare("1.9.9", "1.10.0", &ordering) == REPO_FORGE_OK);
    assert(ordering < 0);
    assert(repo_forge_semver_compare("2.0.0", "1.99.99", &ordering) == REPO_FORGE_OK);
    assert(ordering > 0);
    assert(repo_forge_semver_compare("1.0.0", "1.0.0", &ordering) == REPO_FORGE_OK);
    assert(ordering == 0);
    assert(repo_forge_semver_compare("bad", "1.0.0", &ordering) == REPO_FORGE_INVALID_VERSION);
    assert(ordering == 0);
    assert(repo_forge_semver_compare("1.0.0", "1.0.0", NULL) == REPO_FORGE_INVALID_ARGUMENT);
}

static void release_gate_requires_evidence(void) {
    assert(repo_forge_release_ready(5U, 5U, "1.0.0") == 1);
    assert(repo_forge_release_ready(5U, 4U, "1.0.0") == 0);
    assert(repo_forge_release_ready(0U, 0U, "1.0.0") == 0);
    assert(repo_forge_release_ready(5U, 5U, "broken") == 0);
}

int main(void) {
    registry_is_complete();
    semver_parsing_is_strict();
    semver_comparison_is_numeric();
    release_gate_requires_evidence();
    puts("repo-forge C17 anchor: 4 groups passed (5 apps, 120 operations, 120 fields)");
    return 0;
}
