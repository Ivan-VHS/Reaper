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
| 3 | Validate profile structure and core-instruction length | All exported values parse as JSON-compatible Reaper literals; unique exports; core text under 8,000 characters | In progress | High |
| 4 | Publish artifact on a focused feature branch | Branch exists; content committed with an auditable SHA; default branch untouched | Ready | High |
| 5 | Open a reviewable PR and collect workflow evidence | PR URL and actual run IDs recorded; no merge/auto-merge | Predicted | Medium |
| 6 | Repair any syntax/lint/CI issues found on the PR | Failed check reproduced, corrected and rerun on the new head SHA | Predicted | Medium |
| 7 | Verify profile integration contract with a real host | Host import and capability binding demonstrated without ambient I/O | Predicted | Low |
| 8 | Add adapter contracts for repository reads, branch/file writes and PR operations | Typed operations, permission scopes, SHA conflict rules and failure modes documented | Predicted | Medium |
| 9 | Add automated conformance tests for policy gates | Tests cover permissions, stale SHA, idempotency, duplicate prevention and bounded repair | Predicted | Medium |
| 10 | Promote the profile after independent review | Versioned compatibility note, verified import evidence and maintainer approval | Predicted | Low |

## Execution notes

- The current artifact is intentionally declarative. It contains no network, filesystem, subprocess or GitHub side effects.
- Do not add a dummy C file or code task manifest for this static-data/documentation change.
- Do not merge the PR, enable auto-merge, change branch protection, publish a release or grant additional credentials as part of this task.
- A successful file upload or syntax-shaped literal check does not prove runtime import, GitHub API integration, CI success or production readiness.