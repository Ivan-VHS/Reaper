# NEXT-10 — Reaper delivery across nine repositories

**Date:** 2026-12-13  
**Task:** Implement the Reaper application layer and delivery contracts in Reaper, Pytyliki, OPlague, Ynifed, SAM, MEMENTO, Kaskad, DAK and VentuSample.  
**Delivery branch:** `feat/reaper-first-app-layer-2026-12-13` in each repository.

## Outcome and boundaries

The task adds a central Reaper delivery policy, repository-owned Reaper application adapters, Reaper regression fixtures, task-language manifests and CI invocation paths. Native ownership is preserved: Pytyliki owns bounded native mechanisms; OPlague remains read-only; Ynifed keeps its YNI grammar and six-member federation; MEMENTO keeps Capsule persistence; Kaskad remains mathematics-first; DAK keeps kernel enforcement; VentuSample keeps specialized C++20 DSP; SAM's host adapter keeps GitHub side effects.

The Typed IR change closes one verifier gap: function parameter ranges must be ordered, contiguous, non-overlapping and cover the parameter table. The existing CTest target is reused; no duplicate test target was added.

This delivery does **not** claim full Reaper native AOT, complete optimizer/runtime/bootstrap, complete native ABI parity, real hardware validation, peer execution, proof completion, remote merge execution or DSP parity. Those remain gated by separate evidence.

## Known / Inferred / Unknown

- **Known:** all nine repositories are accessible and each has a dedicated feature branch and open pull request; the current PR diffs contain the intended source, test, task-manifest and workflow paths.
- **Known:** existing owner contracts and entry-point code were inspected before adding adapters.
- **Known:** the central Typed IR implementation and its existing C test target are present; the verifier and C regression fixture were updated.
- **Inferred:** the Reaper reference runtime should execute the new `.rpr` fixtures because the modules use existing language constructs and exported owner APIs. This still requires the newly wired CI jobs to prove.
- **Unknown:** fresh job conclusions, reference-runtime / VM parity for each new `.rpr` fixture, and the downstream behavior under each repository's pinned Reaper toolchain.
- **Unknown:** end-to-end native loader/runtime/boot execution and cross-repository production readiness.

## Rolling ten-stage horizon

| # | Deliverable | Dependency and acceptance gate | Confidence | Status |
|---:|---|---|---|---|
| 1 | Inspect nine repository contracts and language owners | Repository trees, AGENTS files, Reaper workstream maps and current application surfaces inspected | High | Verified |
| 2 | Add typed application contracts and owner-boundary adapters | Nine `.rpr` application modules; forbidden effects fail closed; DSP/kernel/device ownership remains local | High | Implemented; CI pending |
| 3 | Add deterministic regression fixtures | One Reaper test fixture for each downstream application plus central delivery checks | High | Implemented; execution pending |
| 4 | Harden Typed IR parameter ownership verification | C verifier rejects overlapping and gapped ranges; existing `native-typed-ir` CTest target covers positive and negative cases | High | Implemented; CTest pending |
| 5 | Wire repository CI to the new `.rpr` fixtures | Existing Reaper workflows include changed paths and run `--check` plus the new fixture | High | Implemented; CI pending |
| 6 | Verify every Reaper fixture on reference runtime | All nine repository-specific application checks emit their expected PASS sentinel | Medium | Ready after queued CI |
| 7 | Verify VM parity where the owner workflow supports it | Reference runtime and VM produce identical acceptance decisions for applicable fixtures | Medium | Predicted |
| 8 | Reconcile interface/version drift | Adapter contracts match owner APIs; stale pins or syntax gaps are corrected with regression tests | Medium | Predicted |
| 9 | Complete independent review and merge gates | Required checks, human review, branch protection and merge eligibility all pass | Medium | Blocked on stages 6–8 |
| 10 | Expand compiler/runtime/native milestones from fresh evidence | Next-10 refreshed from the merged state; optimizer, bootstrap, loader and runtime work split into executable acceptance gates | Medium | Predicted |

## Execution evidence

- Pull requests opened: Reaper #834, Pytyliki #566, OPlague #432, Ynifed #81, SAM #24, MEMENTO #70, Kaskad #341, DAK #566 and VentuSample #401.
- Reaper's existing typed-IR CTest target was extended; no standalone test target or generated code was introduced.
- New repository workflows now include the added Reaper fixtures. At the time of this forecast update, fresh CI runs had been created but were still queued; therefore no test pass is claimed.
- No PR was merged, no release was published and no remote merge, privileged hardware operation or external side effect was performed.

## Replan trigger

Refresh this forecast after the first completed CI run in each repository, any syntax/runtime failure, any owner-contract mismatch, or any review finding. Execute the next ready repair in the same delivery branch; do not mark queued or unobserved checks Verified.

## Follow-up execution on 2026-12-13

- Added standalone Reaper CLI entry points to Pytyliki, OPlague, Ynifed, SAM, MEMENTO, Kaskad, DAK and VentuSample. The central ninth entry point remains `applications/ecosystem_delivery/main.rpr`.
- Updated each existing Reaper application workflow to syntax-check and execute its CLI entry point, asserting the app-specific readiness sentinel. Where the repository already supports both engines, the workflow also checks reference-runtime / VM parity.
- Added a DAK C11 request-envelope adapter with explicit **virtual address**, **physical address**, **length**, **page size**, permissions, capability identity, flags and reserved fields. The native validator rejects overflow, misalignment, missing capability identity, unsupported flags and write+execute mappings. Reaper's DAK policy layer now supplies virtual and physical addresses as distinct fields.
- Corrected the DAK mapping adapter to call DAK's existing `page_mapping_admit(virtual_base, physical_base, bytes, permissions)` contract without substituting a page size for a physical base or byte count.
- Added the full native envelope layout to both Reaper and C regression fixtures; process envelopes serialize the complete C11 structure and mapping envelopes preserve both address spaces.
- Corrected the optimizer regression output count to 15 groups (the original 13 plus two bitwise/shift groups).
- Added feature-branch push triggering to Reaper's native C17 evidence workflow so CMake/CTest can run on the delivery branch without relying only on the PR workflow gate.
- Diagnosed SAM's isolated Reaper job checkout failure: SAM's Git repository uses the SHA-256 object format; its new Reaper job now initializes Git with SHA-256 before checkout. The next SAM workflow run is the acceptance check for this fix.
- A local container build was attempted for DAK but could not clone GitHub because the container has no network DNS access. No local C compile or Reaper runtime execution is claimed.

### Updated evidence status

- **Implemented:** nine Reaper application entry points, owner-local Reaper modules, tests, manifests, workflow path triggers and executable CI steps.
- **Observed:** GitHub created feature-branch CI runs for the new app checks in Pytyliki, OPlague, SAM, MEMENTO, Kaskad, DAK and VentuSample. At the latest observation, those runs were queued; SAM's first Reaper-only job attempted checkout and failed before the code checks because of Git object format. A corrected job is now committed.
- **Observed:** Reaper's initial PR workflow launches ended with `action_required` and zero jobs, indicating a GitHub workflow approval gate rather than a failing compiler test. Native C17 now also runs on `feat/**` push events; this push-run result remains pending.
- **Not verified:** no new Reaper application fixture, DAK C11 target, Reaper Typed IR C regression or optimizer C regression has yet been observed passing in CI.
- **Not completed:** full compiler optimizer implementation beyond existing optimizer coverage, complete runtime/bootstrap/ELF loader, full Pytyliki native ABI parity, full graphical desktop applications, actual DAK kernel integration on hardware, SAM remote GitHub auto-merge, remote Ynifed execution, MEMENTO Capsule persistence replacement, Kaskad proof completion, or VentuSample DSP replacement.

- Resolved the Ynifed add/add conflict by leaving the independently-created main workflow untouched, removing the duplicate-path file from the feature branch, and creating the uniquely named `.github/workflows/reaper-federation-app.yml`. The PR head subsequently returned `mergeable=true`.
- Extended the Typed IR negative fixture to cover a trailing, unowned parameter-table entry in addition to gap/overlap cases.
- Added optimizer regression coverage for the already-implemented bitwise constant folds and invalid shift count. This is test coverage, not a claim of new optimizer semantics.
- SAM's object-format workaround now configures Git SHA-256 before all 20 checkout steps in the existing polyglot workflow, not just before the new Reaper job. The next full workflow run is still queued; the fix is not yet CI-proven.
- Current PR states: all nine are open; eight returned mergeable=true at the latest API snapshot, including Ynifed after conflict resolution. No PR has been merged.
