# Reaper bounded self-improvement loop v1

**Host adapter:** `reaper/self_improvement.py`  
**Language source boundary:** `selfhost/**/*.rpr`  
**Regression fixtures:** `selfhost/**/*_tests.rpr` and `selfhost/**/tests/*.rpr`  
**Status:** Implemented host orchestration; model/provider integration is pluggable.

## Purpose

`SelfImprovementLoop` closes the gap between Reaper's existing evidence and evolution ledgers and the current quality-only `EvolutionEngine`. It accepts a sequence of candidate unified diffs from a caller-supplied proposal provider, tests each candidate in a disposable Git worktree, retains only candidates that pass all gates, and returns the resulting diff for independent human review.

This is bounded, proposal-driven source evolution. It is not an unrestricted self-modifying process, a model service, an operating-system sandbox, an automatic commit/push mechanism, or merge authority. The caller owns the proposal provider and any model credentials. The provider is never assumed to have run unless it returns a patch; a successful status is backed by the check results in the report.

## Cycle

1. Confirm that the selected path is the Git repository root and that its checkout is clean. Capture the exact base commit.
2. Create a detached temporary Git worktree. Run baseline Python syntax checks, the Python unit suite and the Reaper self-host test runner when present. A failing baseline stops before the provider is called.
3. Ask the provider for one `PatchProposal` using the cycle number, base commit, previous feedback, accepted patch fingerprints and prior candidate diff.
4. Apply the patch only in the temporary worktree. Reject empty, duplicate, oversized, binary, whitespace-invalid, deleted, renamed, symlinked or out-of-scope changes.
5. Require both a production `.rpr` source change and a Reaper `.rpr` regression fixture. Changes are confined to `selfhost/`; the Python host, workflows, dependency manifests and other repositories cannot be modified by a candidate.
6. Run the repository Python tests, the Reaper self-host runner, static checks for changed `.rpr` sources and every changed Reaper test fixture. Each process has a timeout; the Reaper CLI also keeps its configured interpreter resource limits.
7. Keep a passing candidate in the temporary worktree so the next provider call can build on it. On failure, discard only the latest candidate while preserving earlier verified candidates. Stop on repeated patch bytes or the configured cycle budget.
8. Remove the worktree and return a machine-readable report plus the accepted unified diff. No repository file is changed and no commit is created in the user's checkout.

## API

```python
from pathlib import Path

from reaper.self_improvement import (
    PatchProposal,
    SelfImprovementLoop,
)


def propose(context):
    # Connect this function to an explicitly configured reviewer/coding model.
    # It should return a unified Git patch, or None when no further change is justified.
    patch_text = your_patch_generator(
        cycle=context.cycle,
        base_commit=context.base_commit,
        previous_feedback=context.previous_feedback,
        accepted_diff=context.current_diff,
    )
    if not patch_text:
        return None
    return PatchProposal(
        patch=patch_text,
        summary="One measurable Reaper language improvement",
    )

report = SelfImprovementLoop(
    ".",
    propose,
    max_cycles=3,
    timeout_seconds=600,
).run()

print(report.to_json())
if report.ready_for_review:
    Path("reaper-improvement.patch").write_text(
        report.accepted_patch,
        encoding="utf-8",
    )
```

`max_cycles` is limited to 1–8. Individual patches are limited to 1 MiB, 32 changed files and 5,000 changed lines. A provider must return `PatchProposal` or `None`; summaries are limited to 512 characters. A non-clean checkout, invalid provider response, failed baseline, failed candidate or repeated patch stops the loop with a distinct report status.

## Review and promotion

`ready_for_review` means only that the accepted diff passed the configured gates in the recorded worktree. It is not an approval. The resulting patch must be inspected, applied to a focused topic branch, reviewed, and checked by the repository's normal CI and protected-branch rules. The loop never commits, pushes, approves its own change, enables auto-merge, or merges a pull request.

The module performs process orchestration, Git worktree management and test invocation only. Reaper language implementation remains in `.rpr`; the existing `selfhost/ivhs_evolution_core.rpr` and `selfhost/ivhs_orchestrator.rpr` remain the normative Reaper-native task/evidence/improvement lifecycle. This host adapter does not claim compiler self-hosting or native backend parity.