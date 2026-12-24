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
- The C17 lexer/parser implement a narrower statement and expression subset; native AOT supports a bounded scalar-program subset, not the full reference grammar.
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

## Audit and promotion contract

### Tier-0 discovery

An audit starts by recording the exact repository, branch/ref, commit, working-tree state when available, and the commands actually executed. If repository access is unavailable, the affected code is **UNVERIFIED**; memory, prior reports and architecture documents are not implementation evidence. Request exactly these three inputs before making repository-specific claims:

1. A repository tree or file inventory.
2. The relevant CI/build log, including the command and target.
3. One representative .rpr program and its expected behavior.

When the repository is accessible, do not stop at Tier-0: inspect the implementation and run the narrowest relevant checks.

### One compact core

The current executable compatibility surface is the grammar in [Language Canon v1](LANGUAGE_CANON.md), not the union of every token or architecture proposal in the repository. Keep declarations, functions, blocks, current control flow, modules and the single :: composition operator as the small surface. The existing Python result/option helpers and explicit FFI adapters are implementation capabilities with their own maturity; they do not imply that every proposed match, extern, generic or native ABI form is already part of the grammar.

A feature such as match is promoted into the core only after its grammar, typed semantics, IR, runtime behavior, diagnostics and target support have one versioned contract and conformance evidence. Until then it remains an RFC/experimental feature and is not silently accepted by the default profile.

### Reaper Core v1 target

The intended Core v1 capability set is deliberately small:

- Declarations, functions, modules and the existing structured control flow.
- A first-class `match` expression/statement with exhaustiveness and unreachable-arm diagnostics.
- Explicit `Result` and `Option` values and propagation/recovery rules.
- Explicit C-FFI declarations with a documented, checked ABI boundary.

This is the **target contract**, not a statement that all four areas are already complete. The current mainline grammar supports declarations, functions, current control flow and module import/export. Result/Option helper values and a Python-hosted C-FFI adapter exist, but their source-language and native-target guarantees are narrower than the target contract. The default parser must not accept a partial `match` or FFI form as if it were portable Core v1. Promote each item only with AST/typed semantics, IR, interpreter/VM behavior, diagnostics and the declared backend conformance cases.

Until that work lands, report the actual accepted grammar and implementation level from the code and conformance manifest; do not label the full target set "implemented".

### Tiered target support

| Tier | Claim allowed | Minimum evidence |
|---|---|---|
| 1 — Host/reference | A named host implementation supports a declared source subset | Golden .rpr corpus, positive and negative cases, deterministic outputs and JSON diagnostics |
| 2 — Native/cross/ELF | A named native or cross target supports a declared subset | Reproducible build, executable/object inspection, target execution where available, ABI and failure-path tests |
| 3 — DABI64 / Duck | A specific DABI64 or Duck target is supported | Tier-2 evidence plus golden structure layout, alignment, argument/return calling convention, symbol, relocation and error-boundary tests on the target or a documented emulator |

A target is not supported merely because a backend name, header, ABI document or code-generation stub exists. Publish support per target and per feature; do not generalize a scalar AOT subset into full language parity.

### Single conformance source

conformance/manifest.v1.json is the shared executable source corpus. It records each program, expected observable result or failure, and the targets that have actually declared support. The same fixtures must be used by the interpreter, compiler, editor language service/LSP and each backend that advertises the relevant feature.

Diagnostics are part of the contract: compare stable stage, code, severity and source-span presence/coordinates, not only human-readable messages. Editor adapters may format the message and range for LSP, but must not invent a different error code or source location. A new fixture that is not implemented by a target must explicitly record that target as unsupported with a reason.

### Phase exit gate

A phase is closed only when all three are present:

- A documented interface and its compatibility boundary.
- At least one positive and one negative executable test (or a written reason why one class is inapplicable).
- Evidence recorded in the change report's M — Code Changes and N — Tests sections, including exact commands and results.

If a command was not run, report it as NOT RUN. If a file or target was not inspected, report it as UNVERIFIED. A plan, test fixture, token registration or CI workflow is not proof that the feature passed.

### Operator admission rule

A new operator or alternate spelling—including ::, |> and -+—must have an RFC/grammar entry, maximal-munch and prefix-collision lexer tests, parser positive/negative tests, and at least two real .rpr use cases before promotion. It remains experimental and rejected by the default grammar until all required gates pass. The existence of a catalog token is not acceptance.

### Documentation budget

Keep the normative in-tree set small: the language canon, its machine-readable projection, this engineering gate and the conformance manifest. Add a narrowly scoped ABI/CLI contract only when code or tests need it. Broad roadmap volumes and post-v1 guides are deferred until an executable feature requires them; every implemented documentation claim must link to a test or build result.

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
