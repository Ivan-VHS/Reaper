# Reaper-native self-improvement loop v1

**Implementation:** selfhost/self_improvement_loop.rpr  
**Conformance:** selfhost/self_improvement_loop_tests.rpr  
**Example:** examples/self_improvement_loop.rpr

## Ownership

The proposal lifecycle, cycle budget, evidence schema, candidate manifest validation, de-duplication, rejection/acceptance transitions, feedback context and review output are implemented in Reaper source. The previous Python implementation and its Python-only tests are removed.

Reaper source is the policy authority. It does not grant arbitrary filesystem, process, network or model-provider effects to ordinary programs. A separately authorized host adapter must:
- calculate SHA-256 over the exact UTF-8 patch bytes;
- create and remove a disposable detached Git worktree;
- apply a patch and verify the applied file list against the candidate manifest;
- run the baseline and candidate checks; and
- return the attested check records to the Reaper coordinator.

The coordinator refuses to advance without all required baseline and candidate checks. The patch_integrity, worktree_isolated and scope_integrity records are explicit host attestations, not claims that Reaper itself performed Git or process operations.

## Lifecycle

si_loop_new validates the pinned base revision, a cycle budget of 1–8 and four passing baseline checks. si_loop_prompt_context creates a deterministic proposal envelope. si_loop_submit_candidate accepts only a bounded unified diff manifest containing additions/edits under selfhost/, production .rpr sources and *_tests.rpr fixtures. It rejects path traversal, duplicate paths, deletions, renames, binary patches and oversized changes.

After the host adapter has applied and tested the proposal, si_loop_record_candidate_result requires seven checks: exact patch integrity, isolated worktree, scope integrity, source syntax, repository regressions, the Reaper self-host suite and every changed Reaper fixture. A failed candidate is recorded as rejected and cannot enter the accepted set. A repeated digest stops the loop. Successful candidates remain available to subsequent proposal context and to si_loop_accepted_patches for human review.

The loop never writes to the user's checkout, creates commits, pushes branches, approves pull requests or merges changes. Reaching the cycle budget yields a review state only when at least one candidate passed every required gate.

## Run

Run the conformance module through the current Reaper bootstrap runtime:

```sh
python -m reaper selfhost/self_improvement_loop_tests.rpr
python -m reaper examples/self_improvement_loop.rpr
```

The test module is also included in selfhost/reaper_test_runner.rpr.

## Status boundary

This is a Reaper-native coordinator and conformance-tested state machine. It is not a self-hosting compiler, a model service, or an implicit host-effects runtime. End-to-end autonomous patch application requires a separately implemented and explicitly authorized effect adapter.
