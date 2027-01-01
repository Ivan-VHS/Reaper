# Reaper no-Python bootstrap implementation ledger

**Baseline reviewed:** `main` at `d8f4616c38e3dceda03e5371896d97173bda9e79` (2026-12-25).  
**Purpose:** evidence ledger for the 100-action no-Python bootstrap programme. This document deliberately distinguishes an existing prototype from a verified bootstrap.

## Stage-zero repair in this change

- The CLI previously registered `--operators` and `--operators-json` twice. The duplicate registration is removed; the pair remains mutually exclusive.
- A regression test now verifies the mutual-exclusion contract.
- A stage-zero integration smoke test executes one small project containing an exported function, a module import, a list, a loop, indexing, and output.
- Correction: the reviewed `main` parser contains `_block_inner()` but not the `_block()` wrapper used by parser call sites. The consolidated PR #1205 restores the bounded wrapper and its `finally`-based depth accounting. This branch does not contain that parser repair and is superseded.

## Existing implementation evidence and boundary

| Area | Evidence in the repository | Qualification |
|---|---|---|
| Python reference CLI/runtime | `reaper/cli.py`, `reaper/parser.py`, `reaper/runtime.py`, `reaper/modules.py` | Still depends on Python; this is a stage-zero oracle, not a Python-free deliverable. |
| Reaper-authored compiler pipeline | `selfhost/compiler.rpr`, `selfhost/compiler_pipeline.rpr` | Reaper source stages exist; the pipeline is still invoked through the Python CLI in CI. |
| Compiler stage facade | `selfhost/compiler_authority.rpr` and tests | Explicitly reports `PARTIAL`; it validates a C17 artifact envelope, not a self-hosted executable. |
| C17 host runtime | `src/compiler_runtime.c`, `include/reaper/compiler_runtime.h` | A bounded host-runtime surface; not proof of complete language/runtime parity. |
| Python-absent native build | `.github/workflows/native-python-absent.yml` | Builds the C-only `reaper-c` toolchain with Python absent. This does not yet compile the Reaper-authored `.rpr` compiler from a verified seed. |
| Bootstrap contract | `selfhost/bootstrap_contract.rpr`, `selfhost/bootstrap_contract_tests.rpr` | Contract and test code exist; passing them under the Python reference runtime is not a no-Python bootstrap. |

## Release gates

The programme's decisive gates remain **NOT VERIFIED**:

1. Stage2 and stage3 generated C17 must match byte-for-byte.
2. The complete declared bootstrap conformance corpus must pass on stage2.
3. A hash-verified seed must build the compiler in an environment where Python is absent.

Until all three gates have execution logs and reproducible artifacts, the project must not describe the compiler as self-hosting or release-ready without Python.

## Next implementation order

1. Keep the CLI and parser stage-zero tests green.
2. Generate a machine-readable inventory of the Python package and its import closure; classify the minimal bootstrap set.
3. Freeze the bootstrap subset and its builtin/construct contract.
4. Make the Reaper-authored frontend, typed IR, verifier, C17 backend and runtime executable without the Python interpreter.
5. Add stage0 → stage1 → stage2 → stage3 reproducibility checks and a checked seed artifact.
6. Move package, test, formatting, LSP and release tooling only after their native Reaper replacements are independently tested.

No item above is marked complete solely because a specification or source file exists.
