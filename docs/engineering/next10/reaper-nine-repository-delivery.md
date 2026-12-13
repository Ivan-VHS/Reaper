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
