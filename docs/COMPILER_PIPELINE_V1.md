# Reaper compiler pipeline v1

**Status:** experimental; self-hosted execution-kernel increment, not a stable release  
**Entry points:** `selfhost/compiler.rpr`, `selfhost/execution_kernel.rpr`  
**Conformance fixtures:** `selfhost/compiler_pipeline.rpr`, `selfhost/execution_kernel_tests.rpr`, `selfhost/execution_kernel_native_smoke.rpr`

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
  -> multi-block verified CFG
       -> Reaper-authored IR VM (`vm_core.rpr` + `runtime_core.rpr`)
       -> Reaper-authored x86-64 System V GAS assembly (`native_backend_core.rpr`)
       -> verified host C17 source emission (explicit opt-in)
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
- integer +, -, *, // and % expressions;
- scalar comparisons ==, !=, <, <=, >, >= over same-type i64 or bool operands;
- `when`/`otherwise` and `loop while` control flow;
- `break` and `continue` inside `loop while`, lowered to explicit CFG jumps;
- expression statements, whose unused pure results can be eliminated.

Names resolve in declaration order. Declarations inside a conditional or loop block are local to that block and do not escape it; shadowing an existing name is currently rejected. Binding types are inferred from their initializer. Assignment requires a mutable binding and an exact type match; there are no implicit numeric conversions in this slice.

The parser recognizes a wider grammar than this compiler backend. Functions, calls, lists, `each`, imports and exports remain outside this semantic/lowering slice and fail with an explicit unsupported-feature diagnostic. `break` and `continue` are accepted only in a `loop while` body and are rejected elsewhere with `RPR-E3112`. `yield` is rejected at module scope because function lowering is not part of this pipeline slice. Decimal literals are also rejected for this backend. A recognized token or parsed AST node does not imply executable compiler support.

## Stage contracts

| Stage | Current representation / invariant |
|---|---|
| Tokens | Existing Reaper token records with line and column |
| AST | Existing bootstrap program AST: `[kind, token, value, children]` |
| Semantic model | Ordered symbol table; branch/loop-local declarations, duplicate, unresolved, immutable-write, condition and assignment-type checks |
| Typed AST | `reaper.typed-ast.v1`; every emitted name has a binding ID, every node has a type, effects and a bounded span |
| HIR | `reaper.hir.v1`; typed source-level tree, preserving node identity and source spans |
| MIR | `reaper.ir.v1`; verified multi-block module with typed instructions and explicit terminators |
| CFG | `reaper.cfg.v1`; block-to-successor projection from the verified MIR, including loop-control edges |
| Optimization | Constant folding and conservative liveness-based DCE remain enabled for the one-block SSA-like subset. Multi-block CFG currently takes a verified identity pass; branch-sensitive folding/DCE is withheld until dataflow and dominance are implemented. |

The straight-line lowering emits uniquely named temporaries and retains the existing linear optimizer. CFG lowering uses explicit memory slots for mutable bindings and block-local temporaries; control-flow edges are explicit and verified, so no implicit phi nodes are introduced. The verifier checks unique slots, slot references, local def-use ordering and successor existence. Full dominance proofs, branch-sensitive SSA construction and phi elimination are still not implemented.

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
| `RPR-E3112` | `break` or `continue` used outside a loop |
| `RPR-E4107` | Loop-control node reached CFG lowering without an active loop |
| `RPR-E3199` | Internal Typed AST construction/validation failure |
| `RPR-E4101`–`RPR-E4105` | Typed AST to MIR lowering or MIR verification failure |
| `RPR-E4201` / `RPR-E4202` | Optimizer input/output verification failure |
| `RPR-E4301` | CFG projection failure |

The pipeline is bounded to one million source code points. The lexer retains its own token/source limits. Linear optimization is finite; multi-block optimization is currently an identity pass that preserves verified CFG topology. C17 source and native assembly output are each bounded to 4 MiB.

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

compile_source constructs and verifies IR. compile_c17 returns the versioned `reaper.c17-artifact.v1` envelope. The Reaper-written `kernel_run` entry compiles the same source and passes verified optimized IR to `vm_execute`. `kernel_emit_native` passes that IR to `native_emit`, which returns `reaper.native-assembly.v1` GAS text for x86-64 System V ELF. The C17 and GAS emitters return source artifacts; a host C compiler or assembler/linker still creates the executable.

## Explicitly not implemented

The native backend now emits x86-64 System V GNU assembler for i64/bool constants, scalar arithmetic/comparisons, memory slots, branches, jumps, loops and integer/bool `emit`. It applies checked add/sub/mul and floor-correct signed division/modulo, and fails closed for unsupported opcodes/types. It does not yet implement instruction selection over a target-independent machine IR, register allocation, spilling, other architectures, direct ELF/PE/Mach-O/COFF object writing, relocations, symbol resolution, static/dynamic linking, executable loading or a general target ABI. The C17 emitter remains available separately; its host compiler performs machine-code generation. Text emission, aggregates and function calls remain outside both new native and VM slices where unsupported.

The next compiler gates are: canonical UTF-8 byte spans and source maps; functions, parameters, calls and broader lexical scopes; dominance and branch-sensitive SSA/phi; effect-aware CFG optimization; typed target-independent machine IR; and native object emission/linking/loading behind independently qualified ABI contracts.
