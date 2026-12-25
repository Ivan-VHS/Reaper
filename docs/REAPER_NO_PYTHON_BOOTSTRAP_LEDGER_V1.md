# Reaper no-Python bootstrap implementation ledger

**Baseline:** `main` at `d8f4616c38e3dceda03e5371896d97173bda9e79` (2026-12-25).  
**Status:** Stage-0 repair and initial source inventory are implemented in the candidate branch; the full no-Python bootstrap is not yet demonstrated.

## Stage-0 repairs in the candidate

- Removed the duplicate direct registrations of `--operators` and `--operators-json`; the mutually-exclusive group remains canonical.
- Restored `Parser._block()` as the bounded block-entry wrapper around `_block_inner()`.
- Enforced `MAX_BLOCK_DEPTH`; its counter is decremented in `finally`, including parser-error paths.
- Added CLI exclusivity, nested block-span, integrated CLI smoke, and Reaper-source smoke coverage.
- Added a focused, executable bootstrap source-inventory contract.

## Step-1 bootstrap subset inventory (initial, partial)

The current compiler pipeline imports a seven-module Reaper source closure:

1. `selfhost/compiler_pipeline.rpr`
2. `selfhost/compiler.rpr`
3. `selfhost/lexer_core.rpr`
4. `selfhost/program_parser_core.rpr`
5. `selfhost/typed_ast_core.rpr`
6. `selfhost/ir_core.rpr`
7. `selfhost/optimizer_core.rpr`

The recorded graph has six direct import edges. The initial observed builtin set is `assert`, `push`, `size`, and `token_is_reserved`. The corresponding versioned contract is `selfhost/bootstrap_subset.rpr`, and its executable assertions are `selfhost/bootstrap_subset_tests.rpr`.

This is only the compiler pipeline's currently observed import closure and minimum inventory. It does not yet classify every Python file in `reaper/`, prove that the listed builtins are exhaustive for every transitive helper, or demonstrate that Stage 0 can compile these modules.

## Existing implementation boundaries

| Area | Repository evidence | Current qualification |
|---|---|---|
| Python reference runtime | `reaper/cli.py`, `reaper/parser.py`, `reaper/runtime.py`, `reaper/modules.py` | Still used as the reference execution host. |
| Reaper-authored compiler | `selfhost/compiler.rpr` and its five imported stage modules | Source pipeline exists; execution through Python is not self-hosting. |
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

1. Complete a machine-generated inventory and import graph for all tracked `reaper/*.py` modules; distinguish reference-only code, required bootstrap code, tools, applications, and dead code.
2. Freeze the minimal compiler import closure and all transitive builtin/construct dependencies.
3. Make the Reaper lexer/parser/typed AST/IR verifier/C17 backend and runtime able to compile and execute that closure without Python.
4. Add stage0 → stage1 → stage2 → stage3 deterministic rebuild and byte-equality gates.
5. Publish a hash-verified seed and prove the same build in Linux, Windows, and macOS environments without Python.
6. Migrate the remaining CLI, test runner, formatter, package manager, LSP, and release automation only after native replacements pass independent conformance tests.

Do not mark a stage complete merely because a source file, manifest, CI command, or contract exists. Record implementation and test evidence separately.
