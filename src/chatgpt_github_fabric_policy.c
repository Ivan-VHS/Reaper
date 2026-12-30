#include "reaper/vhs_agent_github_fabric_policy.h"

#include <stddef.h>
#include <string.h>

static int matches_one_of(const char *value, const char *const *items,
                          size_t item_count) {
    size_t index;

    if (value == NULL || value[0] == '\0') {
        return 0;
    }

    for (index = 0U; index < item_count; ++index) {
        if (strcmp(value, items[index]) == 0) {
            return 1;
        }
    }

    return 0;
}

int reaper_vagf_action_is_allowed(const char *action) {
    static const char *const allowed[] = {
        "read.repository",
        "read.pull_requests",
        "read.issues",
        "read.workflow_runs",
        "read.pull_request_files",
        "write.issue_comment",
        "write.step_summary"
    };

    return matches_one_of(action, allowed, sizeof(allowed) / sizeof(allowed[0]));
}

int reaper_vagf_action_requires_human(const char *action) {
    static const char *const gated[] = {
        "write.repository_content",
        "push.branch",
        "merge.pull_request",
        "enable.auto_merge",
        "change.repository_settings",
        "change.actions_secrets",
        "deploy.release"
    };

    return matches_one_of(action, gated, sizeof(gated) / sizeof(gated[0]));
}

int reaper_vagf_trigger_is_allowed(const char *trigger) {
    static const char *const triggers[] = {
        "pull_request",
        "issues",
        "issue_comment",
        "workflow_run",
        "workflow_dispatch",
        "schedule"
    };

    return matches_one_of(trigger, triggers, sizeof(triggers) / sizeof(triggers[0]));
}
