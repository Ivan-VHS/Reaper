# Reaper bootstrap recovery status

**Baseline:** `main` at `d8f4616c38e3dceda03e5371896d97173bda9e79`  
**Work branch:** `feat/bootstrap-cli-parser-repair`  
**Scope:** restore the stage-0 Python reference CLI/parser path and make the existing
Reaper-authored compiler smoke fixtures mandatory on this workflow.

## Implemented in this recovery slice

- Removed the duplicate registration of `--operators` and `--operators-json`.
  The two reporting modes are now registered once and remain mutually exclusive.
- Restored `Parser._block()` as the guarded entry point for block parsing. It
  enforces the existing `MAX_BLOCK_DEPTH` limit and restores the depth counter
  using `finally`, including on parser errors.
- Added tests for CLI option construction, mutual exclusion, nested control-flow
  blocks, and the block-depth boundary.
- Added a focused workflow that runs the CLI/parser regression tests, the
  Reaper-authored compiler pipeline fixture, and both C17 emission fixtures.

## Evidence and limits

The baseline repository contains 265 tracked Python modules under `reaper/`
(including applications and tools); this is an inventory count, not a migration
classification. The repository already contains native C17 compiler/runtime
components and a Python-absent native build workflow. Those prove only their
declared native C targets, not Reaper self-hosting.

This slice does **not** claim that the compiler builds itself, that stage2 and
stage3 are byte-identical, or that a seed build works without Python. Those
claims remain blocked until the native Reaper frontend, complete-program
backend, runtime, native CLI/test runner, and seed chain have executable
conformance evidence.

## Acceptance gates still open

- Confirm the complete repository CI is green after this repair.
- Resolve any remaining compiler-pipeline or C17 fixture failures surfaced by
  the focused workflow.
- Produce the bootstrap-subset inventory and dependency graph from the actual
  `selfhost/` import closure.
- Verify the self-compile stage chain and deterministic stage2/stage3 output.
- Verify a clean seed build in a container where Python is absent.
- Configure and verify required branch-protection checks. The current GitHub
  integration cannot read the branch-protection endpoint, so this setting is
  not changed by this commit.
