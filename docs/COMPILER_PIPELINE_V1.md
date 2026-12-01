# Reaper compiler pipeline v1

**Status:** experimental, executable Reaper-authored bootstrap pipeline  
**Entry point:** `selfhost/compiler.rpr` — exported `compile_source(source, source_id)`  
**Conformance fixture:** `selfhost/compiler_pipeline.rpr`

This implementation connects existing Reaper-written frontend, Typed AST, IR-verifier and optimizer modules into one deterministic compile operation. It is a deliberately bounded vertical slice, not a claim that every Reaper language feature or target backend is complete.

## Pipeline

```text
.rpr source
  -> lexer_core.rpr
  -> token stream
  -> program_parser_core.rpr
  -> canonical bootstrap AST
  -> name resolution + type checks
  -> Typed AST v1
  -> HIR v1 (typed source-level tree)
  -> MIR / reaper.ir.v1
  -> IR verification
  -> constant folding + dead-code elimination
  -> IR verification
  -> CFG projection
```

The pipeline is implemented in Reaper source. The existing lexer, parser, Typed AST validator, IR verifier and optimizer were split into reusable core modules; their original self-check fixtures remain as small import-based wrappers.

## Supported source slice

The current end-to-end compiler accepts:

- `make name := expression` immutable bindings;
- `vary name := expression` mutable bindings;
- `change name := expression` assignments to existing mutable bindings;
- `emit expression` observable output operations;
- signed-64-bit integer literals in the positive literal range;
- text, boolean and unit literals as values;
- integer `+`, `-`, `*`, `//` and `%` expressions;
- expression statements, whose unused pure results can be eliminated.

Names resolve in declaration order at the current top-level scope. Binding types are inferred from their initializer. Assignment requires a mutable binding and an exact type match; there are no implicit numeric conversions in this slice.

The parser recognizes a wider grammar than this compiler backend. Syntax such as functions, calls, lists, conditionals, loops, imports and exports is rejected by semantic lowering with an explicit unsupported-feature diagnostic. `yield` is rejected at module scope because the language only permits it inside `craft` functions, and function lowering is not part of this pipeline slice. Decimal literals are also rejected for this backend. A recognized token or parsed AST node does not imply executable compiler support.

## Stage contracts

| Stage | Current representation / invariant |
|---|---|
| Tokens | Existing Reaper token records with line and column |
| AST | Existing bootstrap program AST: `[kind, token, value, children]` |
| Semantic model | Ordered top-level symbol table; duplicate, unresolved, immutable-write and assignment-type checks |
| Typed AST | `reaper.typed-ast.v1`; every emitted name has a binding ID, every node has a type, effects and a bounded span |
| HIR | `reaper.hir.v1`; typed source-level tree, preserving node identity and source spans |
| MIR | `reaper.ir.v1`; verified basic block with typed instructions and explicit terminator |
| CFG | `reaper.cfg.v1`; block-to-successor projection from the verified MIR |
| Optimization | Constant folding through the shared Reaper optimizer core, followed by conservative liveness-based dead-code elimination; non-folded arithmetic is retained as potentially trapping (division by zero / not-yet-standardized overflow), and optimized IR is verified again |

The current lowering emits uniquely named temporaries, so value updates form an SSA-like sequence for the supported straight-line subset. There are no branch joins or phi nodes yet. CFG currently contains one block; branch and loop lowering are not implemented.

Source spans in this bootstrap slice use code-point offsets, matching the current Reaper-authored Typed AST validator. They are half-open and bounded by the source length. They are **not yet canonical UTF-8 byte offsets** and are not a replacement for the planned UTF-16 editor projection.

## Diagnostics

The entry point returns `["OK", pipeline]` or a structured error beginning with `["ERR", code, message, line, column]`.

| Code | Meaning |
|---|---|
| `RPR-E0001` / `RPR-E0002` | Invalid source identity / source-size limit |
| `RPR-E1001` | Lexical error |
| `RPR-E2001` | Parser error |
| `RPR-E3101`–`RPR-E3107` | Name, declaration, mutability, type, feature or integer-literal error |
| `RPR-E3108` | `yield` used at module scope; function lowering is not supported yet |
| `RPR-E3199` | Internal Typed AST construction/validation failure |
| `RPR-E4101`–`RPR-E4105` | Typed AST to MIR lowering or MIR verification failure |
| `RPR-E4201` / `RPR-E4202` | Optimizer input/output verification failure |
| `RPR-E4301` | CFG projection failure |

The pipeline is bounded to one million source code points. The lexer retains its own token/source limits. Optimization is a finite linear pass over the current one-block IR.

## Result layout

On success, the second result item is a versioned array:

| Index | Value |
|---:|---|
| 0 | `reaper.compiler-pipeline.v1` |
| 1 | Source identity |
| 2 | Tokens |
| 3 | Parsed AST |
| 4 | Typed AST module |
| 5 | HIR module |
| 6 | Verified pre-optimization MIR |
| 7 | CFG projection |
| 8 | Verified optimized MIR |
| 9 | Optimization counts: `[before, after, folded, removed]` |
| 10 | Semantic symbol table: `[binding_id, name, inferred_type, mutable]` |

The entry point constructs IR; it does not execute the program or write an object file.

## Explicitly not implemented

This change does not add instruction selection, target machine IR, register allocation, spilling, x86_64/ARM64/RISC-V encoding, ELF/PE/Mach-O/COFF writers, relocations, symbol resolution, static/dynamic linking, executable loading or a runtime ABI. The existing experimental C17 scalar AOT path remains a separate backend and has not been migrated by this pipeline change.

The next compiler gates are: canonical UTF-8 byte spans and source maps; broader lexical scopes and function signatures; typed branch/loop CFG construction with phi nodes; full verifier invariants for SSA/use-def and effects; target-independent machine IR; and a separately qualified native backend that consumes the verified IR rather than bypassing it through the AST.
