#ifndef REAPER_VHS_AGENT_GITHUB_FABRIC_POLICY_H
#define REAPER_VHS_AGENT_GITHUB_FABRIC_POLICY_H

#ifdef __cplusplus
extern "C" {
#endif

/* Host-side mirror of the Reaper policy's deliberately small effect allowlist.
 * A positive result permits only the named API operation, not arbitrary I/O. */
int reaper_vagf_action_is_allowed(const char *action);
int reaper_vagf_action_requires_human(const char *action);
int reaper_vagf_trigger_is_allowed(const char *trigger);

#ifdef __cplusplus
}
#endif

#endif
