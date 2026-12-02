# Reaper Self-Hosting Bootstrap

## Objective

Move language implementation logic into Reaper source files. The finished compiler must be able to compile and rebuild its own source; merely renaming the Python or C implementation does not count as self-hosting.

## Current status — Stage 0, partial Stage 1, and compiler-core slices

**selfhost/lexer.rpr** is the first executable frontend component implemented in Reaper itself. It performs scanning in Reaper functions and uses only the language's existing string indexing, lists, comparisons, loops, flow-independent control statements and standard collection operations. The Python interpreter is only the bootstrap host that executes this Reaper program.

The stage-0 lexer currently covers ASCII identifiers and digits, keywords, decimal/integer literals, strings and escapes, comments, newlines, punctuation, operators and source positions. It returns a structured error token for an invalid character or malformed string. The Python lexer accepts Unicode identifiers; that compatibility gap is deliberate and must be closed before the self-hosted lexer can replace the reference lexer.

The bootstrap tests execute Reaper source and check its internal assertions. This proves that the tested logic runs as Reaper code under the reference interpreter; it does **not** prove a self-hosting compiler, full frontend parity, or native execution.

### Stage 1: Pratt expression parser (partial)

**selfhost/parser.rpr** implements a Pratt parser in Reaper source. It consumes the same token-array shape emitted by the bootstrap lexer and builds compact array-form expression nodes. Implemented forms are literals, names, unary expressions, grouping, list literals, function calls, indexing and infix operators. The precedence table matches the reference parser, including the **::** operator and right-associative exponentiation.

The bootstrap assertions cover arithmetic precedence, exponentiation associativity, source-located unary nodes, flow composition, nested call/list/index expressions, missing delimiters and trailing-token errors.

This is deliberately **not** a complete parser replacement: declarations, function definitions, control-flow statements, block grammar and parity with the reference AST are not yet implemented. The parser output is a stage-local representation, not the canonical AST contract. The reference frontend remains the compatibility oracle.

### Reaper-written compiler foundations

The following executable Reaper source modules extend the bootstrap beyond tokenization and expression parsing:

| Source | Implemented contract | Explicit boundary |
|---|---|---|
| selfhost/source_map.rpr | Code-point-based line starts, offset lookup, half-open spans, containment and span merging | Offsets are not UTF-8 byte offsets; backend conversion and full Unicode normalization remain separate |
| selfhost/diagnostics.rpr | Versioned diagnostic records, stable RPR- codes, severities and source-located notes | Host rendering, localization and fix-it application are not implemented here |
| selfhost/module_graph.rpr | Bounded local manifest validation and deterministic topological ordering; unknown, duplicate and cyclic dependencies are rejected | No file discovery, package registry, semantic-version solver or network access |
| selfhost/semantic.rpr | Conservative expression type analysis for literals, names, lists, unary and binary operators; errors use stable RPR-T codes | Calls/indexes and host values remain Any; declaration checking, full scope resolution and complete type inference are not implemented |
| selfhost/effects.rpr | Validates function effect declarations, required capabilities, caller-to-callee effect compatibility and manifest grants | Validation does not grant permissions or execute host operations; OS broker integration remains separate |
| selfhost/ir.rpr | Expression-subset lowering into canonical IR v1 and a verifier for register definitions, operand reads and block termination | One entry block only; complete typed AST lowering, CFG, effects, ownership and serialized IR remain pending |
| selfhost/bytecode.rpr | Expression-subset lowering into stack bytecode v1 and a verifier that simulates stack depth and validates termination | Structural verifier only; bytecode serialization, VM execution, type verification and native parity remain pending |
| selfhost/optimizer.rpr | Conservative constant folding for boolean logic and string concatenation; unsupported numeric operations remain untouched | No numeric folding, code motion, dead-code removal or CFG optimization until typed semantics are available |

IR registers are function-local non-negative integer identifiers. The current IR slice rejects duplicate definitions, undefined reads, malformed operands, unknown instructions and unterminated blocks. Bytecode verification rejects stack underflow, bad argument indices and instructions after RETURN. The optimizer folds only literal boolean operations and string concatenation; numeric text is not parsed or guessed. Unsupported AST forms fail with explicit RPR-E diagnostic identifiers rather than being silently discarded.

These modules are intentionally small executable building blocks. They are not yet wired through a source-level import system, and their independent assertions do not substitute for a full end-to-end compile test. The semantic analyzer deliberately keeps unresolved calls and host-defined values as Any; the effect checker validates declarations but never grants filesystem, process, network, MMIO, IRQ or DMA authority.

### Stage 1b: statement and block parser (partial)

`selfhost/program_parser.rpr` now adds a Reaper-written top-level parser for declarations, mutable assignments, emit/yield statements, function definitions and parameter lists, conditional branches, iteration, while loops, import/export forms, blocks and expression statements. It builds tagged array nodes with source locations and has bootstrap assertions for representative valid programs and malformed declarations.

This is still a stage-local AST, not the canonical Python `Node` contract. It does not provide semantic/name resolution, evaluation, module loading or execution. The Python implementation remains the compatibility oracle; the new parser is only an additional bootstrap slice.

## Bootstrap stages

| Stage | Reaper-written component | Acceptance gate |
|---|---|---|
| 0 | Lexer | Token-by-token parity for the supported language, Unicode and error locations included |
| 1 | Pratt expression parser (partial) | Complete declaration/block grammar, canonical AST parity and shared golden corpus |
| 2 | Source-map, diagnostic, module-graph, expression typing and effect-contract slices | Declaration and block semantics, complete name/type resolution and differential runtime conformance |
| 3 | Expression-subset canonical IR and stack-bytecode construction/verifiers | Full AST lowering, CFG/effects/ownership verification, serialization and malformed-input coverage |
| 4 | Conservative Reaper-native constant-folding slice | Numeric semantics, CFG-aware data flow, fixed-point budgets and differential equivalence |
| 5 | Complete optimizer passes | Differential semantics, bounded fixed-point behavior and reproducible output |
| 6 | Native code-generation frontend | Generated output builds and passes the complete conformance suite |
| 7 | Bootstrap closure | Reaper compiler rebuilds itself reproducibly from a clean Stage-0 toolchain |

## Non-negotiable rules

1. Reaper implementation logic belongs in .rpr sources; host code is limited to bootstrap, platform primitives and test orchestration.
2. Keep the reference implementation as a compatibility oracle until full differential parity is demonstrated.
3. Keep the native C17 runtime/compiler track as an execution substrate during bootstrap; do not claim it is a complete runtime until the full suite passes.
4. Every stage has positive, negative, regression, resource-limit and source-location tests.
5. A stage is not complete because its source file exists. It must pass the stated acceptance gate on a clean checkout.
6. Bootstrap builds must be deterministic and record source hashes, compiler version, target and build inputs.
7. No stage may silently add filesystem, network, process, shell or hardware authority to ordinary Reaper programs.

## Immediate next work

- Close Unicode identifier and normalization parity in the self-hosted lexer.
- Expand token conformance to every keyword, operator, escape, whitespace and malformed-source case.
- Close Unicode identifier parity and complete token-by-token lexer conformance.
- Compare the Reaper-written statement AST against the Python `Node` AST over the same golden source corpus.
- Add semantic analysis and canonical IR construction in Reaper after AST parity is demonstrated.
- Define a versioned canonical AST representation and compare parser output with the Python AST over a shared golden corpus.
- Add differential tests for calls, indexes, list literals, operator precedence, nested blocks and malformed statements.
- Move the CLI, diagnostics, semantic analysis and compiler pipeline into Reaper in dependency order.


## Typed records and explicit platform declarations — partial bootstrap

The Reaper-written statement frontend now parses:

- struct declarations of the form: struct Name { field: Type }, with source-aware field nodes;
- platform declarations of the form: platform Name { property := literal };
- inline exports of structure and platform declarations.

selfhost/type_declarations.rpr validates unique record fields and supported scalar field types, validates a platform descriptor against a deliberately small target profile set, and calculates deterministic scalar C-ABI field offsets, record alignment, and final size. The initial layout subset covers fixed-width integers, f32/f64, bool, ptr, usize, and isize.

The initial target descriptor profiles are:

| Target triple | Object format | Calling convention |
|---|---|---|
| x86_64-unknown-linux-gnu | ELF | System V |
| x86_64-pc-windows-msvc | PE/COFF | Win64 |
| aarch64-apple-darwin | Mach-O | AAPCS64 |
| wasm32-unknown-wasi | WebAssembly | wasm32 |
| x86_64-unknown-none-elf | ELF | System V |

This is declaration and scalar-layout validation only. It does not provide cross-compilation, nested-record or array layout, ownership/borrowing, a production type checker, target object emission, or a freestanding runtime. The production reference parser and native AOT backend remain separate compatibility gates.

