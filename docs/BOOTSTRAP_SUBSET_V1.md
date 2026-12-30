# Reaper bootstrap subset v1

**Status:** frozen inventory contract for the current Reaper-authored compiler core.  
**Not a claim:** this profile does not establish a Python-free build, compiler self-hosting, or stage2/stage3 reproducibility.

## Canonical source order

The machine-readable owner is `selfhost/bootstrap_subset.rpr`; executable positive and negative checks live in `selfhost/bootstrap_subset_tests.rpr`.

| Order | Module | Canonical file | Dependencies |
|---:|---|---|---|
| 1 | Lexer | `selfhost/lexer_core.rpr` | — |
| 2 | Parser | `selfhost/program_parser_core.rpr` | — |
| 3 | Typed AST | `selfhost/typed_ast_core.rpr` | — |
| 4 | IR verifier | `selfhost/ir_core.rpr` | — |
| 5 | Optimizer | `selfhost/optimizer_core.rpr` | — |
| 6 | Compiler | `selfhost/compiler.rpr` | lexer, parser, typed AST, IR, optimizer |
| 7 | Compiler authority facade | `selfhost/compiler_authority.rpr` | compiler |

The validator rejects duplicate module names, malformed module records, and dependencies that are unknown or appear after their consumer. The profile uses one canonical source path per stage instead of treating the larger `selfhost/` directory as an undifferentiated bootstrap graph.

## Host builtins and language forms

The direct runtime builtin inventory observed in the seven listed modules is deliberately limited to:

- `size`
- `push`

This list excludes C library calls embedded in generated C source text (for example `printf`, `fputs`, and `putchar`); those are output of the C17 backend, not Reaper host builtins.

The source-form inventory records declarations, mutation, nested and recursive functions, returns via `yield`, branch/loop/match forms, imports/exports, list literals/indexing, module-member indexing, integer/text/boolean/nothing literals, and the scalar operators listed in the profile. It is a bootstrap implementation subset, not the full normative language grammar.

Any change to the builtin, construct, or operator inventory must update the versioned profile and its negative tests together. A profile mutation without a corresponding version change is rejected.

## Current native C17 implementation slice

The current backend emits:
- statically declared top-level `craft` functions with `i64` parameters and `i64` return values;
- direct statically resolved calls, including forward references and recursion through the IR function table;
- `Array<i64>` literals, local storage, length operations, indexed reads and `each` iteration;
- C string literals with escaping for quotes, backslashes, newlines, carriage returns and tabs;
- separate C control-flow bodies for the main entry point and each craft function.

The present array ABI is intentionally bounded: each C value contains room for 4096 `i64` elements and is copied by value. This is not yet a general heap-backed collection runtime. Arrays are not accepted as craft parameters or return values, maps are not implemented, and cross-module `.rpr` imports are not yet linked into a native C output. Function parameters and return values in this slice are `i64` only. Runtime arithmetic, output and bounds failures propagate to process exit codes.

The native conformance fixture is `selfhost/compiler_functions_c17_smoke.rpr`; its Python-host test compiles the emitted source with a strict C17 compiler and executes it. Passing that fixture proves this vertical slice only, not compiler self-hosting.

## Verification

Run:

```sh
python -m reaper selfhost/bootstrap_subset_tests.rpr
python -m reaper selfhost/reaper_test_runner.rpr
```

The first command currently uses the Python reference interpreter as the host for Reaper-authored tests. It validates the inventory contract; it does not remove Python from the build/test path. The separate native Python-absent workflow still proves only the bounded C17 native toolchain.
