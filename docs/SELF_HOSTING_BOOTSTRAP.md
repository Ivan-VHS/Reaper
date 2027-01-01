# Reaper Self-Hosting Bootstrap

## Objective

Move language implementation logic into Reaper source files. The finished compiler must be able to compile and rebuild its own source; merely renaming the Python or C implementation does not count as self-hosting.

## Current status — Stage 0, partial Stage 1, and initial compiler-core slices

### Stage-0 seed availability

The latest published preview release, `preview-2026-12-04` (published 2026-12-05), is explicitly a source-only snapshot and has no binary assets. Therefore there is currently no published Reaper compiler executable to serve as the stage-0 seed. The repository cannot yet perform a clean, foreign-toolchain-free bootstrap from a released artifact. The C17/Python tracks remain temporary compatibility/bootstrap infrastructure until a verified Reaper seed exists and the stage-1/stage-2 rebuild proof passes.


The self-hosting implementation lives in executable `.rpr` files. The Python reference interpreter currently acts only as the bootstrap host and test orchestrator for these sources. Running a Reaper-written module proves that the module's logic is Reaper code; it does **not** prove a self-hosting compiler or native-code parity.

The stage-0 lexer covers ASCII identifiers, digits, keywords, decimal/integer literals, strings and escapes, comments, newlines, punctuation, operators and source positions. It also recognizes the explicit Unicode script ranges in `selfhost/lexer.rpr` and combining marks. This is a bounded range table, not full Unicode XID_Start/XID_Continue parity: unlisted scripts and newer Unicode assignments remain a compatibility gap. It returns a structured error token for an invalid character or malformed string. Its positions are bootstrap character columns, not yet the canonical UTF-8 byte and editor UTF-16 projections.

The Python test suite executes the Reaper source and checks its internal assertions. This proves that the lexer logic is running as Reaper code; it does **not** prove a self-hosting compiler or complete frontend parity.

### Stage 1: Pratt expression parser (partial)

`selfhost/parser.rpr` implements a Pratt expression parser in Reaper source. It consumes the same token-array shape emitted by the bootstrap lexer and builds compact array-form expression nodes. Implemented forms are literals, names, unary expressions, grouping, list literals, function calls, indexing and infix operators. The precedence table matches the reference parser, including the actual `::` flow operator and right-associative `**`.

The bootstrap assertions cover arithmetic precedence, exponentiation associativity, source-located unary nodes, flow composition, nested call/list/index expressions, missing delimiters and trailing-token errors. Declarations, function definitions, control-flow statements, block grammar and full canonical-AST parity remain incomplete. The Python parser is still the compatibility oracle.

### Compiler-core slices written in Reaper

`selfhost/compiler_core.rpr` adds an executable scalar-expression pipeline over the stage-local AST: symbol lookup, conservative type checks, source-positioned diagnostics, constant folding, stack-bytecode emission, stack-depth verification, and a versioned `REAPER-IR` envelope. The current lowering supports scalar literals, resolved names, unary operations, arithmetic, concatenation, comparisons and boolean operators. It deliberately rejects unsupported calls, collections and flow lowering instead of pretending they are native.

This is an initial compiler-core slice, not a complete semantic analyzer, optimizer, general bytecode runtime or native backend. The scalar bytecode VM described below is a separate, bounded execution slice; the full pipeline still does not emit a Reaper-native object or executable.

### Stage 4: Reaper-authored bounded bytecode VM

`selfhost/bytecode.rpr` now includes an executable interpreter for its verified stack-bytecode v1 profile. `selfhost/native_expression_pipeline.rpr` ties the Reaper-authored tokenizer, Pratt parser, bytecode lowerer/verifier and VM into one source-to-execution API. The VM itself is written in Reaper and supports typed scalar constants/arguments, unary and binary numeric operations, comparisons, boolean operations, string concatenation and return. It enforces per-execution instruction and stack budgets, validates tagged runtime values, rejects division by zero and detects signed i64 overflow. The independent `selfhost/bytecode_vm_tests.rpr` corpus covers success, type/arity errors, overflow and resource limits.

The bytecode v1 verifier now rejects malformed module envelopes and nested records before field access: wrong magic/version, non-list function tables, invalid function/parameter/instruction shapes, non-text opcodes/operators and non-integral parameter indices are covered by negative conformance fixtures. This is structured-record validation, not yet a binary .rbc file decoder or authenticated artifact format.

This is a real Reaper-authored VM slice, but it is still hosted by the current reference interpreter when CI runs the source. The bytecode profile remains expression-oriented: there are no general function calls, branch/loop bytecode, aggregate layouts, async/actor scheduling or host effects. It is not a replacement for the repository's complete runtime yet.

### Frozen bootstrap-subset v1
### C17 function and array lowering

The compiler's C17 backend now has a bounded vertical slice for direct `craft` calls with `i64` parameters/results, `Array<i64>` literals, indexing, length and `each` loops. Arrays currently use a fixed-capacity (4096 element) value representation; this is not the final dynamic collection ABI. The executable fixture is `selfhost/compiler_functions_c17_smoke.rpr`.

This does not yet compile imported `.rpr` modules into one linked native program, nor does it let the compiler compile its own complete source. Python remains the reference host for these tests.


The executable source inventory is now recorded in `selfhost/bootstrap_subset.rpr`, with positive and negative assertions in `selfhost/bootstrap_subset_tests.rpr`. The profile fixes the current compiler-core module order, direct Reaper host builtins (`size`, `push`), source constructs, and scalar operators. Its validator rejects duplicate module names, malformed records, forward/unknown dependencies, and profile growth without a version change. See [Bootstrap Subset v1](BOOTSTRAP_SUBSET_V1.md).

This is an inventory and admission contract for the current Reaper-authored compiler modules. It does not yet inventory or replace all Python modules in `reaper/`, and it does not prove that the profile itself can execute without the Python reference host.

### Reaper-only bootstrap gate

`selfhost/bootstrap_contract.rpr` and its conformance file define the target for removing foreign-language toolchains from every normal build, test, package and release stage. The gate requires a Reaper compiler seed artifact with verified digests, an ordered six-stage bootstrap chain, and the compiler/runtime/stdlib/CLI/test-runner/package-manager/native object pipeline. Any declared foreign language or external compiler/interpreter blocks a final-build claim. The current profile intentionally evaluates as `PARTIAL`; the gate does not mark the project self-contained merely because the contract exists.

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

The Reaper-authored `selfhost/reaper_test_runner.rpr` statically imports six focused Reaper conformance modules for bytecode execution, bootstrap admission, ELF writing, object-pipeline checks, x86-64 code generation and source-to-bytecode execution. The existing Python test harness currently launches this runner through the bootstrap interpreter and checks its aggregate success marker. Thus the test orchestration logic is in Reaper, but the host that starts the runner is still Python.

`selfhost/semantic.rpr` implements deterministic symbol-table validation, duplicate-name rejection, name resolution, direct function/builtin call arity checks and conservative expression type inference. Its current primitive types are `number`, `text`, `boolean`, `list`, `nothing` and `unknown`. Numeric, text-concatenation, logical, comparison, indexing and flow-operator cases are handled explicitly. Diagnostics retain the expression's line and column where available.

| Stage | Reaper-written component | Current evidence / acceptance gate |
|---|---|---|
| 0 | Lexer | ASCII scanning and source positions execute in Reaper; Unicode and complete token-by-token parity remain open |
| 1 | Pratt expression parser | Expression grammar is implemented in Reaper; statement grammar and canonical AST parity remain open |
| 2 | Semantic analysis | Scalar expression type checks and symbol resolution exist; whole-program scopes, effects, regions and full differential parity remain open |
| 3 | Canonical IR and verifier | Versioned scalar expression IR and stack verification exist; canonical whole-program IR and full verifier coverage remain open |
| 4 | Bytecode VM | Reaper source is tokenized, Pratt-parsed, lowered to verified scalar stack bytecode and executed with explicit budgets; general calls, CFG control flow, aggregate values and host effects remain open |
| 5 | Optimizer | Bounded scalar constant folding exists; fixed-point passes, equivalence checks and reproducible optimization remain open |
| 6 | Native code generation and objects | Reaper writes a narrow x86-64 ELF64 ET_REL object from a supplied machine-code `.text` byte array and symbol table; instruction selection, relocation records, multiple sections, linking, loading and executable emission remain incomplete |
| 7 | Bootstrap closure | Not complete; a prebuilt Reaper seed must rebuild the compiler and release without foreign toolchains on a clean host. The Reaper-native test runner exists, but the Python host still launches it |

## Non-negotiable rules

1. Reaper implementation logic belongs in .rpr sources; host code is limited to bootstrap, platform primitives and test orchestration.
2. Keep the reference implementation as a compatibility oracle until full differential parity is demonstrated.
3. Keep the native C17 track only as a temporary compatibility/reference bridge while a Reaper-native object writer, linker, loader and runtime are built. C17 is not permitted in the final Reaper-only build graph.
4. Every stage has positive, negative, regression, resource-limit and source-location tests.
5. A stage is not complete because its source file exists. It must pass the stated acceptance gate on a clean checkout.
6. Bootstrap builds must be deterministic and record source hashes, compiler version, target and build inputs.
7. No stage may silently add filesystem, network, process, shell or hardware authority to ordinary Reaper programs.
8. The final compiler, runtime, tests, package manager, build planner, object writer, linker and release tools are Reaper programs; no foreign compiler, interpreter, assembler or source-language runtime is a required build input.
9. The sole bootstrap root is a prebuilt Reaper compiler artifact with recorded source/build provenance. The compiler must reproduce itself in two consecutive stages before a release can claim independence.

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
