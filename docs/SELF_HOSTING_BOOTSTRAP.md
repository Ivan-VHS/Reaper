# Reaper Self-Hosting Bootstrap

## Objective

Move language implementation logic into Reaper source files. The finished compiler must be able to compile and rebuild its own source; merely renaming the Python or C implementation does not count as self-hosting.

## Current status — Stage 0, partial Stage 1, and initial compiler-core slices

The self-hosting implementation lives in executable `.rpr` files. The Python reference interpreter currently acts only as the bootstrap host and test orchestrator for these sources. Running a Reaper-written module proves that the module's logic is Reaper code; it does **not** prove a self-hosting compiler or native-code parity.

The stage-0 lexer covers ASCII identifiers, digits, keywords, decimal/integer literals, strings and escapes, comments, newlines, punctuation, operators and source positions. It also recognizes the explicit Unicode script ranges in `selfhost/lexer.rpr` and combining marks. This is a bounded range table, not full Unicode XID_Start/XID_Continue parity: unlisted scripts and newer Unicode assignments remain a compatibility gap. It returns a structured error token for an invalid character or malformed string. Its positions are bootstrap character columns, not yet the canonical UTF-8 byte and editor UTF-16 projections.

The Python test suite executes the Reaper source and checks its internal assertions. This proves that the lexer logic is running as Reaper code; it does **not** prove a self-hosting compiler or complete frontend parity.

### Stage 1: Pratt expression parser (partial)

`selfhost/parser.rpr` implements a Pratt expression parser in Reaper source. It consumes the same token-array shape emitted by the bootstrap lexer and builds compact array-form expression nodes. Implemented forms are literals, names, unary expressions, grouping, list literals, function calls, indexing and infix operators. The precedence table matches the reference parser, including the actual `::` flow operator and right-associative `**`.

The bootstrap assertions cover arithmetic precedence, exponentiation associativity, source-located unary nodes, flow composition, nested call/list/index expressions, missing delimiters and trailing-token errors. Declarations, function definitions, control-flow statements, block grammar and full canonical-AST parity remain incomplete. The Python parser is still the compatibility oracle.

### Compiler-core slices written in Reaper

`selfhost/compiler_core.rpr` adds an executable scalar-expression pipeline over the stage-local AST: symbol lookup, conservative type checks, source-positioned diagnostics, constant folding, stack-bytecode emission, stack-depth verification, and a versioned `REAPER-IR` envelope. The current lowering supports scalar literals, resolved names, unary operations, arithmetic, concatenation, comparisons and boolean operators. It deliberately rejects unsupported calls, collections and flow lowering instead of pretending they are native.

This is an initial compiler-core slice, not a complete semantic analyzer, optimizer, bytecode VM or native backend. The emitted instructions are verified structural IR; the file does not yet execute those instructions or generate a host object file.

### Reaper-native framework suite

`selfhost/frameworks.rpr` contains executable, bounded implementations and positive/negative assertions for eight framework families:

- **GalHero:** deterministic dependency ordering, unknown-edge validation, cycle rejection and dependency closure.
- **Call-and-Back:** ordered callback execution, bounded chains, result propagation and execution traces.
- **Stacked Options:** validated option layers, first-layer-wins resolution and deterministic merged output.
- **PerenosiMOST:** versioned schema envelopes and bounded adapter-based migrations.
- **MOST:** named unary operator contracts and ordered transformation traces.
- **Blau:** component/token blueprint validation, unique identifiers and parent/token references.
- **Shashio:** deterministic integer-key sharding and ordered shard merging.
- **Showel Fleppery CODE:** dependency-validated fragment graphs, deterministic source assembly and bounded text replacement.

These are real Reaper functions, not generated line-count padding. They are useful initial framework cores with explicit contracts and limits; broader production APIs, integration points and target-runtime evidence remain future work.

The existing Python test harness only launches these `.rpr` programs through the bootstrap interpreter and checks their single success marker. It does not reimplement framework or compiler behavior in Python.

`selfhost/semantic.rpr` implements deterministic symbol-table validation, duplicate-name rejection, name resolution, direct function/builtin call arity checks and conservative expression type inference. Its current primitive types are `number`, `text`, `boolean`, `list`, `nothing` and `unknown`. Numeric, text-concatenation, logical, comparison, indexing and flow-operator cases are handled explicitly. Diagnostics retain the expression's line and column where available.

| Stage | Reaper-written component | Current evidence / acceptance gate |
|---|---|---|
| 0 | Lexer | ASCII scanning and source positions execute in Reaper; Unicode and complete token-by-token parity remain open |
| 1 | Pratt expression parser | Expression grammar is implemented in Reaper; statement grammar and canonical AST parity remain open |
| 2 | Semantic analysis | Scalar expression type checks and symbol resolution exist; whole-program scopes, effects, regions and full differential parity remain open |
| 3 | Canonical IR and verifier | Versioned scalar expression IR and stack verification exist; canonical whole-program IR, verifier coverage and runtime execution remain open |
| 4 | Optimizer | Bounded scalar constant folding exists; fixed-point passes, equivalence checks and reproducible optimization remain open |
| 5 | Native code-generation frontend | Not complete; generated target output must build and pass the conformance suite |
| 6 | Bootstrap closure | Not complete; clean-room stage builds must rebuild themselves reproducibly |

## Non-negotiable rules

1. Reaper implementation logic belongs in .rpr sources; host code is limited to bootstrap, platform primitives and test orchestration.
2. Keep the reference implementation as a compatibility oracle until full differential parity is demonstrated.
3. Keep the native C17 runtime/compiler track as an execution substrate during bootstrap; do not claim it is a complete runtime until the full suite passes.
4. Every stage has positive, negative, regression, resource-limit and source-location tests.
5. A stage is not complete because its source file exists. It must pass the stated acceptance gate on a clean checkout.
6. Bootstrap builds must be deterministic and record source hashes, compiler version, target and build inputs.
7. No stage may silently add filesystem, network, process, shell or hardware authority to ordinary Reaper programs.

## Immediate next work

- Expand the bounded Unicode range table toward complete identifier-property parity, with golden cases for every supported script and explicit tests for rejected unlisted code points.
- Add UTF-8 byte-span and editor UTF-16 projections without changing the existing canonical token semantics.
- Expand token conformance to every keyword, operator, escape, whitespace and malformed-source case.
- Extend the Reaper-written frontend with declarations, function definitions, blocks, conditionals, iteration and loop statements.
- Define a versioned canonical AST representation and compare parser output with the Python AST over a shared golden corpus.
- Add differential tests for calls, indexes, list literals, operator precedence, nested blocks and malformed statements.
- Move the CLI, diagnostics, semantic analysis and compiler pipeline into Reaper in dependency order.


### Experimental execution-kernel slice

The branch `feat/selfhost-execution-kernel-v1` adds a Reaper-authored execution slice alongside the earlier bootstrap stages:

- `selfhost/lexer_core.rpr` and `selfhost/program_parser_core.rpr` recognize `break` and `continue`; the self-hosted semantic pass rejects either statement outside a loop with `RPR-E3112`.
- `selfhost/compiler.rpr` lowers these statements to explicit CFG jumps: `break` to the active loop exit and `continue` to its condition block.
- `selfhost/runtime_core.rpr` provides checked signed-i64 arithmetic and comparison semantics.
- `selfhost/vm_core.rpr` interprets verified `reaper.ir.v1` with separate value and storage tables plus instruction/output budgets.
- `selfhost/native_backend_core.rpr` emits GNU assembler text for x86-64 System V ELF from that same verified IR. A host assembler/linker still creates the executable.

This remains an experimental feature slice, not a complete self-hosted compiler or native object toolchain. Functions/calls, aggregate and text backend lowering, additional architectures, object writing/relocations and a Python-free bootstrap are not claimed. Conformance is wired into CI; a green source-level fixture or a generated assembly string alone is not a completed native qualification.


### Experimental execution-kernel v2

The execution-kernel v2 increment extends the same verified-IR path rather than introducing a second parser/runtime:
- `each` iterates homogeneous fixed `Array<i64>` literals through explicit `array_len`/`array_get` IR operations and CFG edges;
- `match` supports scalar literal cases and an optional final `otherwise`, lowered to comparisons and branches;
- `defer` registers lexical cleanup blocks and emits LIFO cleanup on block exit, `yield`, `break` and `continue`;
- top-level `craft` functions use a module function table, isolated VM frames, up to six `i64` arguments, direct calls and recursion;
- the native x86-64 System V emitter consumes the same module and emits frame-based argument/return/call and fixed-array operations.

The exact executable limits and conformance fixtures are recorded in [SELFHOST_EXECUTION_KERNEL_V2.md](SELFHOST_EXECUTION_KERNEL_V2.md). This is still an experimental feature slice: the Python interpreter remains the bootstrap host, the native backend emits assembly source rather than object files, and the function/array/match subset is not full language parity.
