# Reaper no-Python bootstrap implementation ledger

**Baseline:** `main` at `d8f4616c38e3dceda03e5371896d97173bda9e79` (2026-12-25).  
**Status:** Stage-0 repair and initial source-subset inventory are implemented in this candidate; the full Python-free bootstrap is not demonstrated.

## Stage-0 repairs

- Removed duplicate direct registrations of `--operators` and `--operators-json`; the mutually-exclusive option group is canonical.
- Restored the missing `Parser._block()` wrapper around `_block_inner()`.
- Enforced `MAX_BLOCK_DEPTH`, decrementing the counter in `finally` so parser-error paths cannot leak nesting depth.
- Added CLI option, nested block-span, integrated CLI, and Reaper-source smoke coverage.
- Added a focused compiler-subset contract and connected it to the existing compiler conformance workflow.

## Bootstrap source subset v1

The normative inventory is `selfhost/bootstrap_subset_v1.rpr`, with executable assertions in `selfhost/bootstrap_subset_v1_tests.rpr`.

The current compiler source closure contains six canonical modules:

1. `compiler.rpr`
2. `lexer_core.rpr`
3. `program_parser_core.rpr`
4. `typed_ast_core.rpr`
5. `ir_core.rpr`
6. `optimizer_core.rpr`

The recorded direct graph has five imports from `compiler.rpr`; each stage module is currently represented as a dependency leaf in this closed inventory. The directly observed compiler-module builtin signatures are `size/1`, `push/2`, and `token_is_reserved/1`. The separate conformance harness uses `assert/2`; it is listed separately because `compiler_pipeline.rpr` is a test entrypoint, not one of the six implementation modules. The source syntax inventory records 19 constructs.

The test harness `selfhost/compiler_pipeline.rpr` is the end-to-end conformance entrypoint; it is not counted as one of the six compiler implementation modules. This inventory is deliberately closed and versioned. It must be regenerated and reviewed when the compiler import closure changes.

**Limit:** this is an inspected source inventory, not proof that Stage 0 can compile all six modules. It does not classify every Python file in `reaper/` or establish all runtime dependencies of the complete project.

## Merge-gate status

GitHub currently reports `main` as protected, but the branch-protection readback has `required_status_checks.enforcement_level = off` and no required status-check contexts. Therefore this API view does not enforce the requested no-merge-before-green gate. The available GitHub actions can read branch protection but cannot update it; repository settings must require the relevant compiler/CI checks before this PR is eligible to merge.

## Existing implementation boundaries

| Area | Repository evidence | Current qualification |
|---|---|---|
| Python reference runtime | `reaper/cli.py`, `reaper/parser.py`, `reaper/runtime.py`, `reaper/modules.py` | Still the reference execution host. |
| Reaper-authored compiler | `selfhost/compiler.rpr` and its five stage modules | Source pipeline exists; execution through Python is not self-hosting. |
| Compiler authority facade | `selfhost/compiler_authority.rpr` and tests | Declares `PARTIAL`; validates a C17 artifact envelope, not a self-hosted compiler executable. |
| Native C17 runtime and backend | `src/compiler_runtime.c`, `include/reaper/compiler_runtime.h`, native compiler sources | Bounded native coverage only; not full language parity. |
| Python-absent native build | `.github/workflows/native-python-absent.yml` | Builds the C-only native compiler with Python absent; it does not currently build the Reaper-authored compiler from a verified Reaper seed. |
| Bootstrap gate contract | `selfhost/bootstrap_contract.rpr` and tests | Encodes required stages and blockers; running it under Python does not prove a Python-free build. |

## Release gates — NOT VERIFIED

The requested completion criteria remain open:

1. Stage2 and stage3 generated C17 outputs must match byte-for-byte.
2. The full bootstrap corpus must pass when compiled and executed by stage2.
3. A hash-verified Reaper seed must build the compiler on a clean host with Python absent.

No seed artifact, stage2/stage3 equality receipt, or clean-host no-Python self-build receipt is claimed by this change.

## Remaining implementation order

1. Generate a machine-readable inventory and import graph for all tracked `reaper/*.py` modules; classify reference-only code, required bootstrap code, tools, applications, and dead code.
2. Prove the subset's transitive import closure and exhaustive builtin/construct requirements.
3. Make the Reaper lexer, parser, typed AST, IR verifier, C17 backend and runtime able to compile and execute that closure without Python.
4. Add stage0 → stage1 → stage2 → stage3 deterministic rebuild and byte-equality gates.
5. Publish a hash-verified seed and prove the same build in Linux, Windows, and macOS environments without Python.
6. Migrate the remaining CLI, test runner, formatter, package manager, LSP, and release automation only after native replacements pass independent conformance tests.

Do not mark a stage complete merely because a source file, manifest, CI command, or contract exists. Record implementation and test evidence separately.
