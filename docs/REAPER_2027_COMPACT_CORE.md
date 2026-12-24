# Reaper 2027: Compact Core, Strong Guarantees

**Status:** engineering direction and acceptance standard; not a claim of completed features.  
**Language authority:** [Language Canon v1](LANGUAGE_CANON.md) and [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md).

## The goal

Reaper should become easier to learn without becoming less capable. The strategy is **a small grammatical core with powerful, composable libraries and a compiler that can prove what it promises**.

A language does not become modern by collecting keywords, operators, adjectives or speculative subsystems. It becomes useful when ordinary programs are short, behavior is predictable, errors are actionable, and the same source has the same meaning across supported targets.

This document is a direction and a set of engineering gates. It does not declare Reaper superior to every language, and it does not promote a planned feature into an implemented one.

## Keep the source language small

The canonical surface remains the existing Reaper grammar:

- Bindings: `make`, `vary`, `change`.
- Functions and results: `craft`, `yield`.
- Output: `emit`.
- Control flow: `when`, `otherwise`, `each`, `in`, `loop while`.
- Values and logic: `true`, `false`, `nothing`, `and`, `or`, `not`.
- Modules: `import`, `export`, `as`.
- Composition: `::`, with one documented meaning: pass the left value as the first argument to the operation on the right.

The language should not gain a new keyword for every library, platform, hardware feature or programming style. Those belong in modules, types, host capabilities and tools. Localized source profiles may provide exact aliases, but they must normalize to the same syntax and semantics.

## What makes the core powerful

| Area | Direction | Required guarantee |
|---|---|---|
| Types | Infer local types; allow explicit types at public and FFI boundaries | No silent narrowing or boolean-as-integer coercion |
| Errors | One structured diagnostic model | Stable code, source span, explanation and actionable fix where possible |
| Effects | Explicit file, process, network, clock, FFI and device capabilities | No ambient authority |
| Memory | Clear ownership and resource lifetime rules | Cleanup on every exit path; bounded resource use |
| Composition | Keep `::` as the one pipeline operator | Predictable evaluation order and lazy behavior only when specified |
| Concurrency | Prefer structured tasks, cancellation and explicit sharing | No unowned background work or implicit data races |
| Compilation | One typed AST and verified IR | A backend rejects unsupported programs before execution |
| Tooling | Formatter, checker, test runner, debugger and language server | The tools use the same parser and diagnostics as the compiler |
| Portability | Portable VM first, native targets second | Cross-target conformance before a target is called supported |

Some items in this table are goals, not present-tense claims. In particular, this document does not add async syntax, ownership syntax, algebraic data types, macros or new backend markers.

## One feature, one implementation path

Every source feature must move through the same evidence chain:

1. Grammar and positive/negative parser fixtures.
2. Canonical AST representation with complete source spans.
3. Name, type and effect validation.
4. Verified IR with explicit control flow and resource behavior.
5. Runtime and backend implementation.
6. Differential conformance tests across every backend that advertises support.
7. Formatter, diagnostics, editor integration and migration notes.

A token catalog entry, parser token, architecture document or example is not proof that a construct is executable. Experimental syntax stays behind an explicit profile until this chain is complete. Silent fallback to a different engine is not a compatibility strategy.

## Current engineering boundary

The repository has a useful reference implementation, but the targets are not yet equivalent:

- The Python tree-walk runtime is the broad compatibility path.
- The bytecode VM is a bounded expression-execution slice, not yet a general-purpose VM.
- The native C17 parser currently accepts one expression; its expression/AOT subset is narrower than the reference grammar.
- Conservative type analysis exists, but it is not yet a sound, complete static type system.
- A shared, span-complete typed AST and IR consumed by all backends remains a central integration task.

These boundaries are intentional release facts, not shortcomings to hide with marketing language.

## Order of work

### 1. Make the existing core trustworthy

Repair parser and source-span invariants, remove duplicate definitions, freeze the current grammar, and run the same positive and negative corpus through the reference parser and every declared frontend.

### 2. Establish one compiler contract

Make the typed AST, source map, diagnostic envelope and verified IR the actual interchange formats. Remove parallel ad-hoc representations only after adapters and conformance tests exist.

### 3. Complete the portable execution path

Extend bytecode to functions, control flow, collections, modules, calls, exceptions/results, resource scopes and source maps. Verify every module before execution and preserve bounded execution.

### 4. Bring native execution into parity

Expand the C17 parser and backend from expression slices to the same declared program subset. Require exact integer, string, failure, evaluation-order and diagnostic conformance before advertising support.

### 5. Add modern capabilities only on a stable foundation

Prioritize sounder types, safe resource ownership, structured concurrency, fast incremental tooling, deterministic packages, WebAssembly and native cross-compilation. Each addition must solve a real user problem and pass the same implementation gates.

## Release acceptance

A Reaper release may claim a capability only when it publishes:

- the exact supported syntax and target matrix;
- executable positive and negative conformance results;
- reproducible performance and memory measurements for named workloads;
- stable diagnostics and source attribution;
- explicit effect and resource boundaries;
- compatibility and migration notes.

"Faster", "safer" and "better" must be measured against named workloads and comparable compiler/runtime settings. No universal superiority claim is meaningful without that evidence.

## Compact example

The example below uses only the established surface and existing collection-flow style:

```reaper
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3]
make result := values :: map(double) :: sum()

emit "sum = " ++ text(result)
```

The intended experience is simple: learn a few forms, compose them consistently, and get stronger guarantees from the implementation rather than memorizing a larger syntax.
