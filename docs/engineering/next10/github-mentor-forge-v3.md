# GitHub Auto-Mentor & Forge v3.0 — NEXT-10 Forecast

**Repository:** `Ivan-VHS/Reaper`  
**Primary workstream:** Domain & Integration Engineering (repository policy/automation profile)  
**Artifact:** `docs/github_mentor_forge.rpr`  
**Scope:** Refine the supplied GitHub automation knowledge profile and publish it through a focused, reviewable branch/PR. This is a documentation/static-data change, not a GitHub API runtime implementation.

## Known / Inferred / Unknown

### Known
- The supplied v2 draft uses `module`, `fn`, `struct`, `enum`, `Vec` and `match`; these are not part of the canonical Reaper surface grammar.
- Canonical Reaper supports `make`, `craft`, `yield`, `export`, maps, lists and text values.
- Repository policy requires canonical Reaper syntax, truthful maturity claims, least-privilege capabilities, focused branches and reviewable PRs.
- Static-data/documentation artifacts are exempt from the C17 implementation-anchor and code-task-manifest requirements.
- The profile itself must not claim to execute GitHub API calls or shell commands.

### Inferred
- The intended consumer is a GitHub automation assistant/host that reads a concise core instruction plus a detailed knowledge profile.
- The profile should guide work across repositories and route by actual ownership rather than assuming every task belongs to Reaper.

### Unknown
- Whether the consuming Reaper runtime/host currently imports this exact static profile shape.
- Which concrete GitHub host adapter and capability schema will consume the policy fields.
- Whether CI runs a parser/conformance check against `docs/**/*.rpr`.

## Ten-stage rolling horizon

| # | Stage / outcome | Acceptance gate | Status | Confidence |
|---:|---|---|---|---|
| 1 | Inspect repository ownership, language rules and Reaper syntax | `AGENTS.md`, language profile, workstream map and canonical syntax inspected | Verified | High |
| 2 | Replace pseudo-Reaper syntax with a static Reaper data module | Only canonical `export make` declarations and supported map/list/text literals; no fabricated runtime API | Verified | High |
| 3 | Validate profile structure and core-instruction length | All 18 exported values parse as JSON-compatible Reaper literals; unique exports; core text is 5,248 characters | Verified | High |
| 4 | Publish artifact on a focused feature branch | Both files committed on `docs/github-mentor-forge-v3`; head SHA `3fa2d56626c322ddfba1a8ae7092d661070caf8f`; default branch untouched | Verified | High |
| 5 | Open a reviewable PR and collect workflow evidence | Draft PR [#929](https://github.com/Ivan-VHS/Reaper/pull/929) is open; latest query returned no workflow runs and no combined statuses | Partially verified | High |
| 6 | Repair any syntax/lint/CI issues found on the PR | Failed check reproduced, corrected and rerun on the new head SHA | Predicted | Medium |
| 7 | Verify profile integration contract with a real host | Host import and capability binding demonstrated without ambient I/O | Predicted | Low |
| 8 | Add adapter contracts for repository reads, branch/file writes and PR operations | Typed operations, permission scopes, SHA conflict rules and failure modes documented | Predicted | Medium |
| 9 | Add automated conformance tests for policy gates | Tests cover permissions, stale SHA, idempotency, duplicate prevention and bounded repair | Predicted | Medium |
| 10 | Promote the profile after independent review | Versioned compatibility note, verified import evidence and maintainer approval | Predicted | Low |

## Execution notes

- The current artifact is intentionally declarative. It contains no network, filesystem, subprocess or GitHub side effects.
- Do not add a dummy C file or code task manifest for this static-data/documentation change.
- Do not merge the PR, enable auto-merge, change branch protection, publish a release or grant additional credentials as part of this task.
- Static structure check: PASS (18 unique exports, all top-level declarations are `export make`, values parse as map/list/text/number/boolean data, core instructions are 5,248 characters).
- Remote read-back: PASS for the initial profile and forecast commits; the forecast is refreshed below to include the PR and live verification state.
- Branch: `docs/github-mentor-forge-v3`; the initial two-file push used head SHA `3fa2d56626c322ddfba1a8ae7092d661070caf8f`; the final head is the subsequent forecast-refresh commit.
- PR: [#929](https://github.com/Ivan-VHS/Reaper/pull/929), draft and open; GitHub reports it mergeable, but no workflow runs or combined status checks were returned at the time of inspection.
- Reaper compiler/runtime import and GitHub host integration: NOT RUN. A successful file upload or static literal check does not prove runtime import, API integration, CI success or production readiness.