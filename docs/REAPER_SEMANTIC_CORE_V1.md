# Reaper Semantic Core v1

**Status:** normative semantic baseline for the currently implemented .rpr language slice  
**Contract:** `reaper.semantic-core/v1`  
**Applies to:** reference tree-walk runtime, bytecode VM, native AOT subset and future backends

## 1. Authority and scope

The language is defined by this document together with [`language/semantic_core.v1.json`](../language/semantic_core.v1.json), the syntax reference and the versioned conformance corpus. These sources are normative. An implementation is not allowed to redefine language behavior merely because its current code behaves differently.

The Python tree-walk implementation is a **temporary executable compatibility implementation and differential oracle**. It is useful evidence about current behavior, but it is not the authority for the language and is not a permanent runtime dependency. The bytecode VM and native compiler are independent implementation paths with different maturity levels.

A semantic change must update, in one reviewable change:
1. this normative contract and the machine-readable contract where applicable;
2. positive and negative conformance fixtures;
3. every implementation whose advertised support includes the changed feature;
4. diagnostics, editor behavior and migration notes affected by the change.

This v1 contract freezes the behavior covered below. It does not silently standardize every reserved token, experimental subsystem, host API or proposed syntax form.

## 2. Source and syntax model

- The source language uses UTF-8 `.rpr` files with ASCII-only keywords, identifiers and syntax tokens. Identifiers match [A-Za-z_][A-Za-z0-9_]*; UTF-8 is allowed inside quoted strings and comments. Non-ASCII source syntax is rejected.
- The canonical pipeline operator is `::`; it passes the left operand as the first argument to the operation on the right.
- `craft` declares a function; `make` declares an immutable binding; `vary` declares a mutable binding; `change` reassigns a mutable binding; `yield` returns from a function; `emit` writes one formatted value.
- `make name: T := value` and `vary name: T := value` are additive typed-binding forms for supported fixed-width integer types; unannotated declarations retain their existing semantics.
- `when` / `otherwise`, `each`, and `loop while` express conditional and iterative control flow.
- Program source has one canonical English ASCII keyword spelling. Localized labels belong in documentation and UI, not in the source lexer.
- Reserved catalog entries are not executable syntax merely because they appear in a token catalog.

The current Python parser represents syntax as a `Node` tree. Its implemented grammar is recorded in [Reaper .rpr Grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md); that grammar profile does not include catalog-only reserved syntax. The parser `Node` shape is not itself the cross-backend AST wire format. A versioned, span-complete AST exchange contract remains a migration deliverable.

## 3. Binding and scope semantics

- Each block introduces a lexical child scope.
- A declaration may not redefine a name already declared in the same scope.
- `make` creates an immutable binding. Reassignment through `change` is an error.
- `vary` creates a mutable binding. `change name := value` updates the nearest lexically visible binding with that name.
- A function closes over the lexical environment in which it is declared.
- Function parameters are local immutable bindings.
- A missing name is a runtime error unless a prior semantic pass rejects it.
- An annotated fixed-width binding has an invariant type and range for its entire lifetime. Initialization and reassignment reject non-integer values, out-of-range values and values tagged with a different fixed-width type. Supported types are `i8`, `u8`, `i16`, `u16`, `i32`, `u32`, `i64` and `u64`.

These rules apply independently of the implementation language, VM representation or backend ABI.

## 4. Evaluation and control-flow semantics

Evaluation order is observable and therefore normative:

1. Expression operands are evaluated from left to right.
2. A call evaluates its callee first, then arguments from left to right.
3. A list literal evaluates elements from left to right.
4. `left :: operation(arg1, arg2)` evaluates `left`, then the operation expression, then explicit arguments from left to right, and invokes the operation with arguments `(left, arg1, arg2)`.
5. `and` and `or` short-circuit. They return an operand value, not a coerced boolean: `and` returns the left operand when it is falsey, otherwise the right operand; `or` returns the left operand when it is truthy, otherwise the right operand.
6. A `when` branch executes in its own lexical scope. Each `each` iteration receives a fresh binding scope. A `loop while` body executes in a child scope on each iteration.
7. `yield` exits the current function immediately. It is invalid at module scope.
8. `emit` evaluates its expression once and sends the formatted value to the configured output sink.

The truthiness and display rules are part of the runtime contract and must be covered by conformance fixtures before a new backend advertises support for them.

## 5. Values, operators and failures

For the bounded uncertainty slice, see [Probabilistic Computation Semantics v1](PROBABILISTIC_COMPUTATION_SEMANTICS_V1.md). Its interval library is additive to the scalar core; it does not change scalar semantics or imply probability-distribution execution.

The current core value model includes integers, finite floating-point numbers, booleans, text, lists and `nothing`. Booleans are not numbers. Arithmetic operators require numeric operands; ordering comparisons (`<`, `<=`, `>`, `>=`) accept compatible numeric pairs or text pairs; equality uses same-runtime-type equality (with recursive list and map comparison); `++` joins text values. Unsupported operand combinations fail rather than silently coercing values.

Integer floor division and modulo follow the language's floor-based sign convention. For example, `-7 // 3` evaluates to `-3` and `-7 % 3` evaluates to `2`. Unannotated integer width and overflow remain **not yet standardized across implementations**: the current tree-walk runtime uses arbitrary-precision host integers, while native AOT is limited to checked signed 64-bit integers. For the newly supported annotated fixed-width bindings (`i8/u8/i16/u16/i32/u32/i64/u64`), both reference engines retain the declared width, check initialization and reassignment ranges, require matching fixed-width operands, and reject arithmetic overflow. Native AOT parity for this feature is not claimed. Programs outside the native i64 range are therefore not a cross-backend conformance case yet; the language must choose and test one rule before native integer parity can be claimed. Division by zero, invalid arithmetic, non-finite floating-point results, invalid indexes, unknown names, immutable reassignment and quota violations fail explicitly.

The language does not promise that error wording is identical across implementations yet. Until the structured diagnostic envelope is implemented, conformance tests compare error class and stable diagnostic fragments. The target diagnostic contract is:
- stable code and severity;
- source identity and half-open primary span;
- human-readable message;
- optional related spans, notes and fix-its.

The compatibility lexer now records both half-open code-point offsets (`start`/`end`) and UTF-8 byte offsets (`byte_start`/`byte_end`), and the source module provides byte-offset line/column lookup. This is useful reference-lexer evidence, not proof of end-to-end cross-backend parity: the Reaper-authored bootstrap Span/SourceMap still use code-point offsets, and one versioned contract connecting tokens, Typed AST, every IR stage and LSP UTF-16 coordinates remains migration work.

## 6. Types, effects and host boundaries

Static type analysis is conservative and incomplete. The current checker infers supported expression types and checks a subset of operators, mutability, indexes and known call arity. It also checks local fixed-width annotations and preserves those declarations into canonical stack IR for the tree-walk and bytecode VM paths. Unknown module and host values may remain `Any`. This is not yet a sound, whole-language type system and does not make every dynamically valid value statically known.

Ordinary expression evaluation does not receive implicit filesystem, network, process, clock or physical-device authority. Resource and host operations are explicit calls governed by runtime contracts and quotas. Native FFI stays opt-in and must use an explicit trusted library path and versioned ABI. A backend must not silently add authority that is absent from the source-level effect/capability contract.

## 7. Typed AST and IR contract boundary

The required target pipeline is:

```text
source
  -> tokens + source map
  -> canonical AST
  -> name resolution
  -> Typed AST (types, binding identity, effects, spans)
  -> verified Reaper IR
  -> backend
```

The repository already has a Python AST, a conservative type checker, a Python stack IR with a verifier, a bytecode assembler/VM, and a separate native C17 AOT compiler. They are not yet one shared pipeline:
- the type checker currently returns diagnostics rather than a canonical Typed AST; a Reaper-native Typed AST v1 schema and structural validator now exist, but no semantic producer constructs typed nodes from the current parser/typechecker yet;
- the Python IR is a stack instruction model; a separate Reaper-authored `reaper.ir.v1` basic-block verifier and schema now exist, but neither is yet a versioned cross-backend producer/consumer pipeline;
- the native AOT compiler currently analyzes the parsed AST directly instead of consuming the same typed IR;
- the native C17 IR and Python IR are not claimed to be equivalent.

Therefore, this v1 establishes semantic authority and an initial executable conformance baseline; it does **not** claim Typed AST v1 or cross-backend IR v1 has shipped. The Typed AST structure is now specified in [language/typed_ast.v1.schema.json](../language/typed_ast.v1.schema.json) and validated by [selfhost/typed_ast.rpr](../selfhost/typed_ast.rpr). That validator is a Reaper-authored structural contract, not a type inference/name-resolution engine. The existing Reaper basic-block IR is documented in [Reaper IR v1](REAPER_IR_V1.md) and [its schema](../language/reaper_ir.v1.schema.json); it is still separate from the Python stack IR and native AST lowering. A typed, self-contained cross-backend IR successor, producer, serializers and adapters remain outstanding.

Every future IR pass must state and verify its preconditions and postconditions. Invalid IR must be rejected before execution or code generation. Optimization is valid only when optimized and unoptimized programs retain the same observable semantics.

## 8. Conformance policy

The initial corpus is in [`conformance/manifest.v1.json`](../conformance/manifest.v1.json). It contains a small seed set, not thousands of tests and not a claim of complete language coverage.

Every fixture declares:
- a stable identifier and feature tags;
- source input;
- expected output or expected failure;
- optional normalized AST and IR snapshots;
- native support status and an explicit reason when unsupported.

The CI suite checks the full seed corpus on the tree-walk runtime and bytecode VM, validates golden AST/IR projections, and compiles/runs the native-supported fixtures when a C toolchain is present. Native support is per fixture; a passing seed corpus is not a whole-language parity claim.

Add cases for evaluation order, short-circuiting, numeric boundaries, errors, scopes, calls, collections, modules, source positions, effects, resources and deterministic side effects before marking the corresponding feature conformant.

## 9. Implementation maturity

| Component | Current status | What it does not prove |
|---|---|---|
| Semantic Core v1 | Normative baseline and machine-readable contract | Standalone executable semantic engine |
| Python tree-walk | Broad compatibility implementation and current differential oracle | Normative authority or permanent target runtime |
| Type checker | Conservative partial AST analysis | Complete static soundness or Typed AST |
| Python IR verifier | Structural validation of the existing Python stack IR | Cross-backend IR equivalence |
| Bytecode VM | Existing VM over the Python IR and runtime host | Independent native runtime or full semantic parity |
| Native AOT | Experimental scalar subset lowered through C17 | Full Reaper compiler, direct object writer or all-feature parity |
| Self-hosted sources | Reaper-written bootstrap modules and partial parser | Self-hosting compiler or bootstrap closure |
| LSP / DAP | Existing editor/debug protocols with documented limitations | Native semantic service or full debugger |
| Package manager, LLVM, WASM, JIT | Roadmap | Shipped functionality |

## 10. Required next gates

The end-to-end status ledger for all fifteen architecture workstreams is maintained in [the Semantic Core migration roadmap](REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md).

1. Expand golden token, AST, span, Typed AST and IR fixtures from the implemented grammar; see [Grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md).
2. Introduce a stable source-map/span contract with UTF-8 byte offsets and explicit UTF-16 projections.
3. Make type analysis produce a verified Typed AST before lowering.
4. Version the canonical IR envelope and make the verifier authoritative for all producers.
5. Refactor the native AOT path to consume the canonical typed representation; do not maintain a second semantic checker indefinitely.
6. Add native/reference/VM differential runs for every fixture whose feature set is supported.
7. Port compiler stages into Reaper source in dependency order and verify each stage on a clean bootstrap chain.
8. Retire Python bootstrap dependencies only after replacement gates pass on clean machines and the full conformance corpus.

Python is a migration aid. The language contract, Reaper-owned compiler and Reaper/Pytyliki execution target remain independent of Python.


## 11. Additive ZDMO extension contract

The ZDMO executable extension is defined separately by [ZDMO Semantic Extension v1](ZDMO_SEMANTIC_EXTENSION_V1.md) and [`language/zdmo.v1.json`](../language/zdmo.v1.json). It adds the four infix operators `+-`, `--`, `=+` and `=$=` without changing the v1 meaning of existing arithmetic or pipeline syntax.

The extension follows the Semantic Core's existing requirements: left-to-right evaluation, explicit failures, source-mapped AST/IR, checked native arithmetic, and explicit resource limits. The tree-walk runtime and bytecode VM implement all four operators. The native AOT scalar subset lowers `+-` and `--` for i64 values; medal and Obscura wrappers are rejected until a matching native ownership/cleanup ABI exists. The C17 core exposes an independent checked contract API, including the bounded Obscura pool.

The machine-readable Semantic Core records ZDMO as an additive extension. Its future type/effect integration does not retroactively make every reserved Reaper token executable, nor does the shared concept map claim that HoTT, quantum execution, general dependent typing or theorem proving have shipped.
