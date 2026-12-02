# Verified Auto-Merge Omega

This repository uses a scheduled, fail-closed controller for native GitHub auto-merge.

## Eligibility

A PR is eligible only when all of these conditions hold:

- It is open, non-draft, targets `main`, and originates in this repository.
- GitHub confirms that the exact current head is mergeable and has no conflicts or unresolved base-branch divergence.
- Every Actions workflow run on the exact head SHA is complete and successful. A whole workflow skipped by its own path filter is tolerated only when it is not on the required-workflow list.
- Every commit check-run and commit status on that SHA is complete and successful.
- Every repository-specific required workflow listed in `auto-merge-omega-policy.v1.json` has a successful `pull_request` or `push` run for that exact head. Path-filtered workflows are mandatory whenever they are triggered; workflows that are not triggered by the changed paths are not falsely treated as failed.
- No latest non-author review is `CHANGES_REQUESTED`. Human approval is not mandatory under this policy; the exact-head policy decision is the automated approval.
- All review threads are resolved.
- The PR head, mergeability, branch protection and review-thread state are rechecked immediately before requesting merge.

The controller records `AUTO_APPROVED_BY_POLICY` only after every required exact-head gate passes, then requests native GitHub squash auto-merge with a head-SHA match. It does not fabricate or impersonate a GitHub reviewer. A provider rule that requires a human approval remains authoritative and can keep the PR queued. The controller refuses to approve or queue a merge unless `main` is actively protected; it never uses administrator bypass and never runs code from a fork. If a previously enabled auto-merge request no longer meets policy, the controller attempts to disable that request.

## Operation

The controller scans all open, eligible mainline PRs every five minutes. A manual `workflow_dispatch` run is also available. New commits, review events and check changes are reevaluated by the next scan. The PR-triggered workflow only validates the controller's syntax and policy; it does not merge from an untrusted PR execution context.

## Domain assurance

The required workflow list is specific to each repository. Engineering repositories require their build, native, security, completeness and architecture checks. Mathematical repositories require the available foundation, theorem/claim/reference, crosswalk, scientific-review and independent-review checks.

The controller enforces the actual machine-check results that exist in the repository. It does not claim to prove a theorem, establish consistency, prove uniqueness, or measure mathematical progress unless a dedicated executable verifier reports that result. Unknown, missing, pending, failed or unreadable evidence blocks auto-merge.

## Trust and recovery

Keep GitHub branch protection or repository rulesets enabled alongside this controller. The `Reaper Main Auto-Merge Ruleset` must be active for `main`; when the branch is reported unprotected, the controller fails closed. The controller does not bypass, weaken or replace those platform controls. If a post-merge regression is discovered, use the repository's normal revert/rollback procedure and record the incident in its issue tracker.
