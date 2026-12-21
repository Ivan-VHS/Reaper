# NEXT-10 — GitHub Auto-Forge Reaper v1

**Task:** implement Reaper-native GitHub Auto-Forge planning and fail-closed release policy  
**Primary workstream:** Domain & Integration Engineering  
**Status:** first implementation slice prepared for PR; host-side apply remains blocked

## Known / Inferred / Unknown

- **Known:** Reaper's implemented grammar supports craft, export, make, vary, change, yield, when, each, lists and imports. The normative grammar excludes enum, struct, Result, Vec and other pseudo-syntax.
- **Known:** docs/REAPER_AUTONOMOUS_EVOLUTION.md defines a C17 transactional apply engine, but no concrete Windows/POSIX Git workspace host or Reaper binding is shipped.
- **Known:** repository policy requires a topic branch, task manifest, Reaper source and a meaningful C17 implementation anchor for code changes.
- **Inferred:** GitHub issue/PR/workflow operations should be host capabilities, not ambient language-runtime functions.
- **Unknown:** which hosted GitHub App permissions and deployment environment a future adapter will receive; no permission is assumed.

## Ten-stage rolling horizon

| # | Deliverable | Dependency / reason | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect grammar, language ownership, transactional apply boundary and repo workflow | Required before source changes | Existing contracts and test patterns inspected | Hidden adapter assumptions; preserve fail-closed boundary | High | Verified |
| 2 | Add Reaper-native target router and plan validation | Stage 1 | Executable .rpr fixture covers valid/invalid plans | Grammar mismatch; use positional lists and current productions | High | Implemented; CI pending |
| 3 | Add check-state summary and no-op/propose decision | Stage 2 | Failed/skip/unavailable/empty checks never report green | Status drift; keep stable state vocabulary | High | Implemented; CI pending |
| 4 | Add patch guard and release-gate policy | Stages 2–3 | Traversal, protected paths, CI, secrets, revision, rollback and approval cases | Reaper module is policy only; native host must repeat checks | High | Implemented; CI pending |
| 5 | Add C17 gate evaluator and negative/boundary tests | Stage 4 | CMake target and native tests | Keep evaluator pure and independent of I/O | High | Implemented; CI pending |
| 6 | Integrate the Reaper conformance fixture into full verification | Stages 2–5 | verify-all runs fixture and marker assertion | Test may expose unsupported builtin/syntax; fix before promotion | Medium | In progress |
| 7 | Obtain GitHub Actions evidence for the PR head commit | Stage 6 | Every required workflow and check tied to exact head SHA | CI delay or branch-specific workflow skip | Medium | Ready |
| 8 | Design a versioned Reaper-to-native request binding | Existing C transactional ABI | Typed schema, capability validation and differential tests | Canonical Typed AST/effect support is incomplete | Low | Predicted |
| 9 | Implement and test a concrete isolated Git/workspace host adapter | Stage 8; platform owner and approval | Real filesystem/Git integration, sandbox/no-network, rollback and race tests | No host adapter source/permissions yet | Low | Blocked |
| 10 | Add GitHub API host adapter for issues, workflows, branch and PR lifecycle | Stage 9; explicit installation scopes | Least-scope auth, SHA-pinned CI, audit, idempotency and manual promotion | External permissions and service contract unknown | Low | Predicted |

## Execution result

The first implementation slice adds Reaper-native policy/planning modules and a C17 release-gate evaluator. It deliberately does not enable Apply, Push, Merge, credential handling or ambient network access. CI and real-host verification must be reported from the PR's actual check runs; local success is not inferred from source creation.
