# Reaper coordination contract — Duck ZERO-N/A v1

Reaper is the portfolio coordinator and global verification owner. DAK owns the local Duck admission mechanism; Reaper must verify that the 13 repository rows describe the same task, point to the same task-record revisions, bind exact artifact commit SHAs and contain successful command receipts.

## Receipt model

Each work-order row binds:

- canonical `repository` and stable `task_id`;
- repository-specific `role` and concrete `contribution`;
- exact `deliverables`, including `.portfolio/task.json`;
- `verification.source_commit`, exact `verification.branch` and one or more passed named commands;
- an `evidence` string containing the exact source commit.

The remote `.portfolio/task.json` must have the same repository, task ID, status, contribution, artifact paths, source commit, branch and passed checks as its work-order row. A task-record update by itself is not enough: Reaper fetches every artifact path from each repository's `main` branch before the global gate succeeds.

## State and ownership

- Reaper owns the exact 13-row registry and global gate.
- Each product repository owns its local implementation and test evidence.
- A local `implemented` receipt does not imply portfolio `verified`.
- Missing, stale, mismatched or failed evidence blocks the global gate.
- The gate reads remote artifacts. It does not execute task-supplied commands, merge PRs, change branch protections or mutate other repositories.
- SAM remains the sole production GitHub merge actuator. Reaper reports eligibility evidence, not a merge decision.

## Verification

Focused tests exercise task-ID mismatch, omission markers, unsafe paths, missing commit provenance, unpassed checks and mismatches between the row and remote task record.

Run:

```sh
python3 -m unittest discover -s tests -p 'test_portfolio_work_order_receipts.py' -v
python3 tools/portfolio_work_order_gate.py
```

The second command requires all 13 exact task records and deliverables to be visible on `main`. A branch-only result is pending until the participating PRs have merged under their required checks.
