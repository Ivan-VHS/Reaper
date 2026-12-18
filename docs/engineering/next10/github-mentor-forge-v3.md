# GitHub Auto-Mentor & Forge v3.1 — NEXT-10 Forecast

**Repository:** Ivan-VHS/Reaper  
**Primary workstream:** Domain & Integration Engineering (repository policy and automation profile)  
**Artifacts:** docs/github_mentor_forge.rpr, .github/workflows/ci.yml, docs/README.md  
**PR:** https://github.com/Ivan-VHS/Reaper/pull/929  
**Scope:** Harden the declarative GitHub automation profile, bind it to a repository CI syntax/structure gate and keep the work isolated from main. This does not implement a GitHub API runtime or grant new host permissions.

## Known / Inferred / Unknown

### Known
- The original v2 draft used declarations that are not part of Reaper's canonical surface grammar.
- Reaper's current source contract uses .rpr, canonical export make declarations, maps, lists and text values; maturity claims must follow actual compiler/runtime evidence.
- Repository policy requires least privilege, focused branches, exact SHA checks, untrusted-input handling, truthful verification and a refreshed NEXT-10 horizon.
- The v3.1 profile contains 26 unique top-level exports. Its core instruction block is 6,519 characters, below the 8,000-character budget.
- The profile explicitly remains declarative: it does not call GitHub APIs, run shell commands, mutate repositories or perform rollback by itself.
- The CI workflow includes a gate that invokes the Reaper parser and checks required exports, unique names, version, core length, safety invariants and token-like literals.
- The feature branch contains current main. The comparison reports ahead 9 / behind 0, with exactly four intended changed paths.
- GitHub queued the Reaper CI matrix for the feature head. The Verified Mainline Auto-Merge workflow skipped this draft PR.

### Inferred
- The intended consumer is a permission-scoped GitHub host/assistant that combines a compact instruction block with detailed policy maps.
- The best next implementation boundary is a separately versioned host capability contract and adapter, not hidden I/O inside this static .rpr file.

### Unknown
- Whether the Reaper parser and complete CI matrix pass on the final head SHA; queued jobs are not completed evidence.
- Whether a consuming runtime imports this exact static profile shape.
- Which GitHub host adapter, versioned capability schema and audit store will consume the policy sections.
- Whether all organization-level repository controls are visible to the connected GitHub integration.

## Ten-stage rolling horizon

| # | Stage / outcome | Acceptance gate | Status | Confidence |
|---:|---|---|---|---|
| 1 | Inspect Reaper ownership, language contract, repository instructions and existing PR state | Source and current branch/base SHAs read; ownership boundaries recorded | Verified | High |
| 2 | Correct the original pseudo-Reaper draft | Profile uses canonical static Reaper declarations only; no unsupported function/type syntax is presented as executable | Verified | High |
| 3 | Strengthen policy to v3.1 | 26 unique exports; capability tiers, bootstrap, pagination/rate limits, PR gates, autofix boundaries, untrusted content, issue lifecycle and release gates present | Verified by static inspection | High |
| 4 | Add profile validation to repository CI | Reaper parser check and explicit static invariants are committed to the CI workflow | Verified as committed; execution pending | High |
| 5 | Refresh this NEXT-10 record and documentation index | v3.1 profile, docs index and current check states are recorded | Verified | High |
| 6 | Reconcile the feature branch with current main | Merge commit preserves main and feature history; compare reports behind_by=0 | Verified | High |
| 7 | Review the complete PR diff | Exactly four intended changed paths relative to current main; no unrelated mainline file is part of the effective diff | Verified | High |
| 8 | Collect live GitHub Actions evidence | Reaper parser gate and relevant checks complete on the final PR head; report actual statuses and run IDs | In progress / queued | Medium |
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
- Documentation index: the Forge profile is discoverable from docs/README.md alongside the general Code Mentor v2 module.

## Execution notes

- No direct write to main; all task changes remain on docs/github-mentor-forge-v3.
- No merge, auto-merge, release, deployment, branch-protection change or credential mutation was performed.
- Verified Mainline Auto-Merge: SKIPPED because the PR remains a draft.
- Profile static inspection: PASS — 26 unique top-level exports; core instructions 6,519 / 8,000 characters.
- Remote read-back: PASS for profile, CI workflow, docs index and this forecast.
- Reaper CI: QUEUED on the last observed head; parser and full workflow results are not yet available.
- Host adapter, runtime import by the downstream consumer and production GitHub mutations: NOT RUN / NOT IMPLEMENTED.
- A file upload or successful commit is not evidence of parser, CI, API integration or production success.
