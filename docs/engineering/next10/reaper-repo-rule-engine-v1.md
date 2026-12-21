# Repository Rule Engine — NEXT-10 forecast

**Task:** replace the uploaded rpr.py rule interpreter deterministic policy/planning core with Reaper and add a bounded native host preflight.
**Current PR:** #931 · feature/reaper-native-repo-rule-engine
**Last refreshed:** 2026-12-18

## Current state

- **Implemented:** Reaper planner source, twenty supporting modifications, rule/condition/action fixtures, explicit GitHub/local host request envelopes, C17 GitHub request validation, C17 regression tests, CI wiring and migration documentation.
- **Awaiting evidence:** GitHub Actions has accepted the PR checks; final parser/runtime and C17 CI results must be read from the latest PR head before calling the implementation verified.
- **Not implemented:** local transactional filesystem adapter, GitHub API transport, credential/capability plumbing, regex parity and end-to-end PR automation from a Reaper process.

## Ten-stage rolling horizon

| # | Outcome | Dependency / reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Map legacy behavior to Reaper-owned planner and host boundary | Uploaded source and target repository contracts | Source tree, grammar, host APIs and ownership inspected | Legacy behavior may rely on Python-specific features; preserve explicit gaps | High | Verified (reconnaissance) |
| 2 | Define versioned snapshot, rule, condition, action and plan records | Required before a deterministic Reaper planner can be authored | Record arity, types, branch/context indices and mode validated | Schema drift; reject unsupported versions | High | Implemented; CI pending |
| 3 | Deliver Reaper-native planner with twenty supporting modifications | Depends on stage 2 | Smoke tests pass on tree-walk and VM; deterministic replay matches | Runtime syntax/API mismatch; fix against grammar and rerun both backends | Medium | Implemented; CI pending |
| 4 | Add typed C17 host request preflight | Repo policy requires a meaningful C anchor; Reaper remains semantic owner | C17 library builds; positive/negative/boundary tests pass | C only sees adapter-supplied symlink/type metadata; require authoritative provider | High | Implemented; CI pending |
| 5 | Integrate CMake and GitHub CI checks plus task manifest | Depends on stage 4 and repository task policy | Exactly one manifest, changed C source/test, CI builds and runs native test | Language gate may reveal additional extension/manifest requirements | High | Implemented; CI pending |
| 6 | Implement a local transactional host adapter | Depends on the local request envelope and a trusted host capability model | Stage/write/fsync/rename or rollback tests, symlink-race tests, generation compare | Runtime has bounded file helpers only; keep implementation in an explicit host service if needed | Medium | Predicted |
| 7 | Implement GitHub REST host adapter | Depends on validated PR request envelope and credential/capability boundary | Branch collision, SHA compare, commit/tree creation, PR, API retry/rate-limit tests | No Reaper HTTP client; use a separate trusted adapter and never broaden ambient effects | High | Blocked pending adapter ownership |
| 8 | Add rule-file compatibility/migration tooling | Depends on documented rule schema and legacy fixtures | Convert representative old rules; compare plan semantics and diagnostics | Python regex syntax cannot be translated losslessly; version regex profile separately | Medium | Predicted |
| 9 | Security and resilience hardening | Depends on stages 6–8 | Hostile paths, symlink parents, binary content, byte quotas, stale SHA, duplicate rules, failure rollback tested | Host metadata may be stale; revalidate immediately before apply | Medium | Predicted |
| 10 | Release and operational handoff | Depends on all required host/runtime gates | Reproducible build, all required checks green, docs/status matrix, reviewed PR | Do not merge or publish without repository protection/review gates | High | Predicted |

## Known / Inferred / Unknown

**Known**
- Reaper owns canonical source-level policy and workflow orchestration in this repository.
- Current .rpr runtime is Python-backed; native C17, Typed IR and VM feature slices have separate maturity boundaries.
- The Reaper source surface inspected for this task supplies literal text operations, not Python regex compatibility or GitHub HTTP.
- The repository requires a meaningful C17 implementation anchor plus one task-language manifest for code PRs.

**Inferred**
- Local transactional writes and remote publication should be separate host adapters consuming the plan envelope.
- A GitHub host adapter should use an exact base-SHA comparison and create only a topic branch plus Pull Request.

**Unknown**
- Whether a future host adapter should live in Reaper itself, Pytyliki, or a dedicated trusted integration service.
- Whether regex support should be a typed Reaper capability, a host adapter, or a separate compatibility profile.
- The exact final CI outcome for the latest PR head until GitHub reports completed jobs.

## Reforecast trigger

Refresh this file after CI completes, after any host-adapter ownership decision, or when the user requests the next migration phase. Do not mark predicted stages as verified without their acceptance evidence.
