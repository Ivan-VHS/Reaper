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
  bootstrap contract tests, the Reaper-authored compiler pipeline fixture, and
  both C17 emission fixtures.
- Recorded the exact import closure of `selfhost/compiler.rpr`: six `.rpr`
  modules and five direct import edges. Added a Node-based CI guard that fails
  when this closure changes without a reviewed manifest update.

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
- Extend the bootstrap profile from the compiler entrypoint closure to a full
  inventory of `selfhost/`, required builtins, and used language constructs.
- Produce the dependency inventory and migration classifications for all 265
  Python modules under `reaper/`.
- Verify the self-compile stage chain and deterministic stage2/stage3 output.
- Verify a clean seed build in a container where Python is absent.
- Configure and verify required branch-protection checks. The current GitHub
  integration cannot read the branch-protection endpoint, so this setting is
  not changed by this commit.
