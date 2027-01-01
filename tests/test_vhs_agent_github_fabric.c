#include "reaper/vhs_agent_github_fabric_policy.h"

#include <assert.h>
#include <stdio.h>

static void allowed_actions_are_exact(void) {
    assert(reaper_vagf_action_is_allowed("read.repository") == 1);
    assert(reaper_vagf_action_is_allowed("read.pull_request_files") == 1);
    assert(reaper_vagf_action_is_allowed("write.issue_comment") == 1);
    assert(reaper_vagf_action_is_allowed("write.step_summary") == 1);
    assert(reaper_vagf_action_is_allowed("write.repository_content") == 0);
    assert(reaper_vagf_action_is_allowed("merge.pull_request") == 0);
    assert(reaper_vagf_action_is_allowed("read.repository.extra") == 0);
    assert(reaper_vagf_action_is_allowed("") == 0);
    assert(reaper_vagf_action_is_allowed(NULL) == 0);
}

static void sensitive_actions_are_human_gated(void) {
    assert(reaper_vagf_action_requires_human("merge.pull_request") == 1);
    assert(reaper_vagf_action_requires_human("push.branch") == 1);
    assert(reaper_vagf_action_requires_human("change.actions_secrets") == 1);
    assert(reaper_vagf_action_requires_human("read.repository") == 0);
    assert(reaper_vagf_action_requires_human(NULL) == 0);
}

static void event_allowlist_is_closed(void) {
    assert(reaper_vagf_trigger_is_allowed("pull_request") == 1);
    assert(reaper_vagf_trigger_is_allowed("workflow_dispatch") == 1);
    assert(reaper_vagf_trigger_is_allowed("push") == 0);
    assert(reaper_vagf_trigger_is_allowed("delete") == 0);
    assert(reaper_vagf_trigger_is_allowed(NULL) == 0);
}

int main(void) {
    allowed_actions_are_exact();
    sensitive_actions_are_human_gated();
    event_allowlist_is_closed();
    puts("VHS_AGENT_GITHUB_FABRIC_C17:PASS");
    return 0;
}
