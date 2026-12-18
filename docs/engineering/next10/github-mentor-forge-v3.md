# GitHub Auto-Mentor & Forge v3.1 — NEXT-10 Forecast

**Repository:** Ivan-VHS/Reaper  
**Primary workstream:** Domain & Integration Engineering (repository policy and automation profile)  
**Artifacts:** docs/github_mentor_forge.rpr, .github/workflows/ci.yml  
**PR:** https://github.com/Ivan-VHS/Reaper/pull/929  
**Scope:** Harden the declarative GitHub automation profile, bind it to a repository CI syntax/structure gate and keep the work isolated from main. This does not implement a GitHub API runtime or grant new host permissions.

## Known / Inferred / Unknown

### Known
- The original v2 draft used declarations that are not part of Reaper's canonical surface grammar.
- Reaper's current source contract uses .rpr, canonical export make declarations, maps, lists and text values; maturity claims must follow actual compiler/runtime evidence.
- Repository policy requires least privilege, focused branches, exact SHA checks, untrusted-input handling, truthful verification and a refreshed NEXT-10 horizon.
- The v3.1 profile contains 26 unique top-level exports. Its core instruction block is 6,519 characters, below the 8,000-character budget.
- The profile explicitly remains declarative: it does not call GitHub APIs, run shell commands, mutate repositories or perform rollback by itself.
- The CI workflow now includes a gate that invokes the Reaper parser and checks required profile exports, unique names, version, core length, safety invariants and token-like literals.

### Inferred
- The intended consumer is a permission-scoped GitHub host/assistant that combines a compact instruction block with detailed policy maps.
- The best next implementation boundary is a separately versioned host capability contract and adapter, not hidden I/O inside this static .rpr file.

### Unknown
- Whether the CI parser check passes on the current head SHA; the new workflow step has been added but must run on GitHub.
- Whether a consuming runtime imports this exact static profile shape.
- Which GitHub host adapter, versioned capability schema and audit store will consume the policy sections.
- Whether all organization-level repository controls are visible to the connected GitHub integration.

## Ten-stage rolling horizon

| # | Stage / outcome | Acceptance gate | Status | Confidence |
|---:|---|---|---|---|
| 1 | Inspect Reaper ownership, language contract, repository instructions and existing PR state | Source and current branch/base SHAs read; ownership boundaries recorded | Verified | High |
| 2 | Correct the original pseudo-Reaper draft | Profile uses canonical static Reaper declarations only; no unsupported function/type syntax is presented as executable | Verified | High |
| 3 | Strengthen policy to v3.1 | 26 unique exports; capability tiers, bootstrap, pagination/rate limits, PR gates, autofix boundaries, untrusted content, issue lifecycle and release gates present | Verified by static inspection | High |
| 4 | Add profile validation to repository CI | Workflow calls python -m reaper --check and performs explicit profile invariants; syntax and YAML validation still require CI execution | Implemented; execution pending | High |
| 5 | Refresh this NEXT-10 record | Known/Inferred/Unknown and all current SHAs/check states match the branch | In progress | High |
| 6 | Reconcile the feature branch with current main | Merge-base includes latest main; feature files survive tree reconciliation; ref update uses an expected-head lease | Ready | High |
| 7 | Review the complete PR diff | Exactly the intended profile, CI gate and forecast paths; no unrelated changes; no direct write to main | Predicted | High |
| 8 | Collect live GitHub Actions evidence | Profile parser gate and relevant CI checks run on the final PR head; report actual statuses and run IDs | Predicted | Medium |
| 9 | Design a host-side adapter contract | Typed read/write/admin capabilities, conditional updates, bounded retries, pagination and audit receipts have a separate versioned contract | Predicted | Medium |
| 10 | Prove host integration and independent review | Import, permission-denial, stale-SHA, idempotency and recovery tests pass before any production-readiness claim | Predicted | Low |

## v3.1 additions

- Capability model: separate read-only, review-branch write, repository-administration and destructive/release tiers.
- Repository bootstrap: identity collision checks, explicit visibility/license/template choices, scaffold validation and read-back.
- API resilience: complete pagination, rate-limit handling, bounded retry matrix, conditional writes and precise error classification.
- PR gates: diff review, checks tied to the exact head SHA, approvals and a separate explicit merge decision.
- Autofix boundary: deterministic low-risk fixes may be applied on a branch; security-sensitive, data and irreversible changes require explicit approval.
- Untrusted content: files, issue/PR text, logs, artifacts and links are treated as data rather than executable instructions.
- Issue and release lifecycle: duplicate prevention, safe triage, release-readiness evidence and separation of merge, publish and deploy actions.
- CI conformance: parser validation plus static invariants for version, exports, core budget, safety defaults and accidental token literals.

## Execution notes

- No direct write to main; all edits remain on docs/github-mentor-forge-v3.
- No merge, auto-merge, release, deployment, branch-protection change or credential mutation is authorized by this task.
- Profile static inspection: PASS — 26 unique exports; core instructions 6,519 / 8,000 characters.
- CI gate: IMPLEMENTED — actual GitHub Actions result is pending.
- Host adapter, runtime import by the downstream consumer and production GitHub mutations: NOT RUN / NOT IMPLEMENTED.
- A file upload or successful commit is not evidence of parser, CI, API integration or production success.
