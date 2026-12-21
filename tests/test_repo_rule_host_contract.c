#include "reaper/repo_rule_host_contract.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

static ReaperRepoRuleGithubRequest make_request(
    const ReaperRepoRuleHostChange *changes,
    size_t change_count)
{
    return (ReaperRepoRuleGithubRequest){
        REAPER_REPO_RULE_GITHUB_SCHEMA,
        "acme/demo",
        "0123456789abcdef0123456789abcdef01234567",
        "main",
        "rpr/fix-readme",
        "rpr: safe repository update",
        changes,
        change_count,
        12U,
        100U,
        1024U,
        8192U,
        20U,
        false
    };
}

static void test_valid_request_and_empty_plan(void)
{
    const char content[] = "safe update\n";
    const ReaperRepoRuleHostChange changes[] = {
        {"docs/generated.md", content, sizeof content - 1U, false, false, false, false}
    };
    ReaperRepoRuleGithubRequest request = make_request(changes, 1U);
    size_t invalid_index = 0U;
    assert(reaper_repo_rule_github_request_validate(&request, &invalid_index) ==
           REAPER_REPO_RULE_HOST_OK);
    assert(invalid_index == SIZE_MAX);

    request.changes = NULL;
    request.change_count = 0U;
    assert(reaper_repo_rule_github_request_validate(&request, &invalid_index) ==
           REAPER_REPO_RULE_HOST_OK);
}

static void test_request_identity_and_branch_guards(void)
{
    ReaperRepoRuleGithubRequest request = make_request(NULL, 0U);
    assert(reaper_repo_rule_github_request_validate(NULL, NULL) ==
           REAPER_REPO_RULE_HOST_INVALID_ARGUMENT);

    request.schema = "reaper.repo-rule.github-pr.v0";
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_INVALID_SCHEMA);
    request = make_request(NULL, 0U);
    request.repository = "acme//demo";
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_INVALID_REPOSITORY);
    request = make_request(NULL, 0U);
    request.base_sha = "not-a-full-sha";
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_INVALID_BASE_SHA);
    request = make_request(NULL, 0U);
    request.head_branch = "feature/no-policy-prefix";
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_INVALID_BRANCH);
    request = make_request(NULL, 0U);
    request.head_branch = "rpr/../main";
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_INVALID_BRANCH);
    request = make_request(NULL, 0U);
    request.base_branch = "../main";
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_INVALID_BRANCH);
    request = make_request(NULL, 0U);
    request.title = "rpr: unsafe\nsecond line";
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_INVALID_TITLE);
    request = make_request(NULL, 0U);
    request.force_push = true;
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_FORCE_PUSH_FORBIDDEN);
}

static void test_path_and_target_guards(void)
{
    const char content[] = "x";
    ReaperRepoRuleHostChange change = {
        "../outside", content, sizeof content - 1U, false, false, false, false
    };
    ReaperRepoRuleGithubRequest request = make_request(&change, 1U);
    size_t invalid_index = SIZE_MAX;
    assert(reaper_repo_rule_github_request_validate(&request, &invalid_index) ==
           REAPER_REPO_RULE_HOST_INVALID_PATH);
    assert(invalid_index == 0U);

    change.path = "/etc/passwd";
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_INVALID_PATH);
    change.path = ".git/config";
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_INVALID_PATH);
    change.path = "src/main.c";
    change.target_is_binary = true;
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_UNSAFE_TARGET);
    change.target_is_binary = false;
    change.target_is_symlink = true;
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_UNSAFE_TARGET);
    change.target_is_symlink = false;
    change.parent_path_contains_symlink = true;
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_UNSAFE_TARGET);
}

static void test_protected_delete_and_content_limits(void)
{
    ReaperRepoRuleHostChange change = {
        "README.md", NULL, 0U, true, false, false, false
    };
    ReaperRepoRuleGithubRequest request = make_request(&change, 1U);
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_PROTECTED_PATH);

    change.path = "src/old.c";
    change.content_bytes = 1U;
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_INVALID_CONTENT);
    change.deleted = false;
    change.content = "x";
    change.content_bytes = request.max_file_bytes + 1U;
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_LIMIT_EXCEEDED);
}

static void test_duplicate_paths_and_resource_budgets(void)
{
    const ReaperRepoRuleHostChange changes[] = {
        {"src/a.c", "a", 1U, false, false, false, false},
        {"src/a.c", "b", 1U, false, false, false, false}
    };
    ReaperRepoRuleGithubRequest request = make_request(changes, 2U);
    size_t invalid_index = SIZE_MAX;
    assert(reaper_repo_rule_github_request_validate(&request, &invalid_index) ==
           REAPER_REPO_RULE_HOST_DUPLICATE_PATH);
    assert(invalid_index == 1U);

    request = make_request(changes, 2U);
    request.max_changes = 1U;
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_LIMIT_EXCEEDED);
    request = make_request(changes, 2U);
    request.max_files = REAPER_REPO_RULE_MAX_FILES + 1U;
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_INVALID_BUDGET);
    request = make_request(changes, 2U);
    request.snapshot_file_count = request.max_files + 1U;
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_LIMIT_EXCEEDED);
    request = make_request(changes, 2U);
    request.max_total_bytes = 1U;
    assert(reaper_repo_rule_github_request_validate(&request, NULL) ==
           REAPER_REPO_RULE_HOST_LIMIT_EXCEEDED);
}

int main(void)
{
    test_valid_request_and_empty_plan();
    test_request_identity_and_branch_guards();
    test_path_and_target_guards();
    test_protected_delete_and_content_limits();
    test_duplicate_paths_and_resource_budgets();
    puts("native repository rule host contract tests: 5 groups passed");
    return 0;
}
