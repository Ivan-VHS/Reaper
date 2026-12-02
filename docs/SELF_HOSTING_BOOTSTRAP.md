# Reaper Self-Hosting Bootstrap

## Objective

Move language implementation logic into Reaper source files. The finished compiler must be able to compile and rebuild its own source; merely renaming the Python or C implementation does not count as self-hosting.

## Current status — Stage 0, partial Stage 1 and a C17 backend slice

selfhost/lexer.rpr is the first executable frontend component implemented in Reaper itself. It performs scanning in Reaper functions and uses only the language's existing string indexing, lists, comparisons, loops, flow-independent control statements and standard collection operations. The Python interpreter is only the bootstrap host that executes this Reaper program.

The stage-0 lexer currently covers ASCII identifiers and digits, keywords, decimal/integer literals, strings and escapes, comments, newlines, punctuation, operators and source positions. It returns a structured error token for an invalid character or malformed string. The Python lexer accepts Unicode identifiers; that compatibility gap is deliberate and must be closed before the self-hosted lexer can replace the reference lexer.

The lexer covers ASCII identifiers and digits, keywords, decimal/integer literals, strings and escapes, comments, newlines, punctuation, operators and source positions. It returns a structured error token for invalid characters and malformed strings. Unicode identifier parity with the Python reference lexer is not implemented yet.

### Stage 1: Reaper-written Pratt expression parser (partial)

`selfhost/parser.rpr` implements a Pratt parser in Reaper source. It consumes the reference token-array shape and builds a deterministic nested array tree for literals, identifiers, unary expressions, parenthesized expressions and infix operators. The precedence table covers flow composition, boolean operators, comparisons, concatenation, arithmetic and right-associative exponentiation. It reports malformed trailing input with source coordinates.

The parser deliberately remains a bounded expression slice. It does not yet parse function calls, indexing, list literals, declarations, function bodies, control-flow statements or the full reference AST schema. It is not a drop-in replacement for `reaper/parser.py` and Stage 1 is **not complete**.

### Bootstrap test contract

The Python unit suite executes both Reaper programs through the reference interpreter:
- `tests/test_self_hosting.py` runs `selfhost/lexer.rpr` and `selfhost/parser.rpr`.
- The tests validate embedded positive and negative assertions for tokens, positions, precedence, associativity, grouping and trailing-token diagnostics.
- The same test is registered with CTest when Python is available, in addition to the regular desktop unit-test workflow.

This proves that the lexer and expression-parser slices execute as Reaper code. It does **not** prove full frontend parity, a self-hosting compiler or native runtime equivalence.

### Stage 1: Pratt expression parser (partial)

selfhost/parser.rpr now implements a Pratt parser in Reaper source. It consumes the same token-array shape emitted by the bootstrap lexer and builds compact array-form expression nodes. Implemented forms are literals, names, unary expressions, grouping, list literals, function calls, indexing and infix operators. The precedence table matches the reference parser, including the actual :: flow operator and right-associative **.

The bootstrap assertions cover arithmetic precedence, exponentiation associativity, source-located unary nodes, flow composition, nested call/list/index expressions, missing delimiters and trailing-token errors. The Python test suite executes both selfhost/lexer.rpr and selfhost/parser.rpr; the same tests are registered with CTest when Python is available.

This is deliberately **not** a complete parser replacement: declarations, function definitions, control-flow statements, block grammar and parity with the Python Node AST are not yet implemented. The parser output is a stage-local representation, not the canonical AST contract. The Python parser remains the reference frontend.

### Native C17 backend slice

The C17 frontend can now lower signed i64 expressions containing integer literals, parentheses, unary + / - and binary + / - / * / into verified IR. A deterministic x86-64 System V ELF backend emits GNU assembler for that IR. The generated function has a documented C ABI, checks overflow and division by zero, and is assembled, linked and executed in the Linux x86-64 CTest smoke test.

This is a real code-generation milestone, but it is **not** Stage 5 completion: declarations, functions, control flow, a general runtime, object-file emission, debug information, the DuckOS ABI and full reference parity remain outside this slice. The native frontend is still written in C17.

### Stage 1: Pratt expression parser (partial)

`selfhost/parser.rpr` now implements a Pratt parser in Reaper source. It consumes the same token-array shape emitted by the bootstrap lexer and builds compact array-form expression nodes. Implemented forms are literals, names, unary expressions, grouping, list literals, function calls, indexing and infix operators. The precedence table matches the reference parser, including the actual `::` flow operator and right-associative `**`.

The bootstrap assertions cover arithmetic precedence, exponentiation associativity, source-located unary nodes, flow composition, nested call/list/index expressions, missing delimiters and trailing-token errors. The Python test suite executes both `selfhost/lexer.rpr` and `selfhost/parser.rpr`; the same tests are registered with CTest when Python is available.

This is deliberately **not** a complete parser replacement: declarations, function definitions, control-flow statements, block grammar and parity with the Python `Node` AST are not yet implemented. The parser output is a stage-local representation, not the canonical AST contract. The Python parser remains the reference frontend.

### Stage 1: Pratt expression parser (partial)

`selfhost/parser.rpr` now implements a Pratt parser in Reaper source. It consumes the same token-array shape emitted by the bootstrap lexer and builds compact array-form expression nodes. Implemented forms are literals, names, unary expressions, grouping, list literals, function calls, indexing and infix operators. The precedence table matches the reference parser, including the actual `::` flow operator and right-associative `**`.

The bootstrap assertions cover arithmetic precedence, exponentiation associativity, source-located unary nodes, flow composition, nested call/list/index expressions, missing delimiters and trailing-token errors. The Python test suite executes both `selfhost/lexer.rpr` and `selfhost/parser.rpr`; the same tests are registered with CTest when Python is available.

This is deliberately **not** a complete parser replacement: declarations, function definitions, control-flow statements, block grammar and parity with the Python `Node` AST are not yet implemented. The parser output is a stage-local representation, not the canonical AST contract. The Python parser remains the reference frontend.

### Stage 1b: statement and block parser (partial)

`selfhost/program_parser.rpr` now adds a Reaper-written top-level parser for declarations, mutable assignments, emit/yield statements, function definitions and parameter lists, conditional branches, iteration, while loops, import/export forms, blocks and expression statements. It builds tagged array nodes with source locations and has bootstrap assertions for representative valid programs and malformed declarations.

This is still a stage-local AST, not the canonical Python `Node` contract. It does not provide semantic/name resolution, evaluation, module loading or execution. The Python implementation remains the compatibility oracle; the new parser is only an additional bootstrap slice.

## Bootstrap stages

| Stage | Reaper-written component | Acceptance gate |
|---|---|---|
| 0 | Lexer | Token-by-token parity for the supported language, Unicode and error locations included |
| 1 | Pratt expression parser (partial); statement parser and canonical AST still pending | Calls, indexes, lists and operators are covered; complete AST parity and statement grammar remain the acceptance gate |
| 1b | Statement and block parser (partial) in `selfhost/program_parser.rpr` | Differential AST/error parity for all statement forms and malformed programs |
| 2 | Semantic analysis and runtime support | Differential conformance against the reference interpreter |
| 3 | Canonical IR construction and verifier | Deterministic IR plus rejection of malformed or unsafe IR |
| 4 | Optimizer passes | Differential semantics, fixed-point budget and reproducible output |
| 5 | Native code-generation frontend and backend | Full generated programs build and pass the supported language conformance suite; the current C17 integer-expression backend is only a slice |
| 6 | Bootstrap closure | Stage-1 rebuilds Stage-1 reproducibly; clean-room Stage-0/Stage-1/Stage-2 builds agree |

## Non-negotiable rules

1. Reaper implementation logic belongs in .rpr sources; host code is limited to bootstrap, platform primitives and test orchestration.
2. Keep the Python implementation as a compatibility oracle until full differential parity is demonstrated.
3. Keep the C17 runtime/compiler track as the native execution substrate during bootstrap; do not claim it is a complete runtime until the full suite passes.
4. Every stage has positive, negative, regression, resource-limit and source-location tests.
5. A stage is not complete because its source file exists. It must pass the stated acceptance gate on a clean checkout.
6. Bootstrap builds must be deterministic and record source hashes, compiler version, target and build inputs.
7. No stage may silently add filesystem, network, process, shell or hardware authority to ordinary Reaper programs.

## Immediate next work

- Close Unicode identifier parity in the self-hosted lexer and test every malformed UTF-8 boundary.
- Expand token conformance to every keyword, operator, escape, whitespace and malformed-source case.
- Extend the Reaper-written frontend with declarations, function definitions, blocks, conditionals, iteration and loop statements.
- Define a versioned canonical AST representation and compare parser output with the Python AST over a shared golden corpus.
- Add differential tests for calls, indexes, list literals, operator precedence, nested blocks and malformed statements.
- Move the CLI, diagnostics, semantic analysis and compiler pipeline into Reaper in dependency order.


## New Reaper-written stages

The current integration branch adds two deliberately bounded stages:

- `selfhost/semantic.rpr` implements a conservative expression-analysis slice over the stage-1 array AST. It infers primitive and list types, checks numeric operators, text concatenation, sequence indexes and known call arity, and preserves the parser's source line and column in diagnostics. Function signatures are explicit inputs; unknown names remain `Any`.
- `selfhost/ir_verify.rpr` validates a versioned `reaper.ir.v1` instruction-array format. It checks opcodes, operands, non-empty names, operation counts and jump targets. It is a bootstrap verifier slice, not yet the production canonical IR verifier and not yet a replacement for `reaper.ir.verify`.

Both sources contain positive and negative assertions and are executed directly by CI using the reference bootstrap runtime. The integration intentionally makes no claim of full parser parity, complete semantic soundness, canonical IR parity or compiler self-rebuild. The next acceptance gate is differential comparison against the Python type checker and IR verifier over a shared golden corpus.


The branch also adds `selfhost/bytecode.rpr`, an expression-level Reaper-to-stack-IR lowering slice for literals, names, lists, indexing, unary/binary expressions, calls and the `::` flow operator. It emits deterministic instruction arrays and rejects unsupported expression nodes. CI executes its positive and negative assertions. Statement lowering, source-map parity and integration with the production VM remain future gates.
