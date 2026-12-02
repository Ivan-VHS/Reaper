# Reaper systems language — quick reference

Reaper is moving toward a low-level systems and hardware language for firmware, embedded software and platform development. The current product keeps its expression-oriented .rpr language while the native compiler and hardware contracts are expanded. [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md) defines normative behavior; the Python runtime is a temporary compatibility implementation and differential oracle. See [the systems-language architecture](docs/HARDWARE_LANGUAGE.md) for the migration plan and implemented boundaries.

| Syntax | Meaning |
|---|---|
| `craft name(args) { ... }` | function |
| `make name := value` | immutable binding |
| `vary name := value` | mutable binding |
| `change name := value` | reassignment |
| `yield value` | function result |
| `emit value` | explicit console output |
| `value :: op(args)` | pass value as first argument |
| `[a,b] :: map(fn)` | collection flow |

```reaper
craft double(x) { yield x * 2 }
make total := [1, 2, 3] :: map(double) :: sum()
emit "total = " ++ text(total)
```

## Expressive syntax contract

Reaper favors concise composition without hidden semantics. The current `::` first-argument flow form remains the canonical pipeline operator; reusable patterns belong in named `craft` functions and standard-library combinators. Localized keyword aliases are explicit exact mappings, not fuzzy spelling rules. Every new syntax form must be specified and tested across the canonical frontend, runtime/VM, diagnostics and editor services before it is described as available. See [Expressive Precision: Syntax Design Rules v1](docs/EXPRESSIVE_PRECISION_SYNTAX_V1.md).

Rules: explicit effects; no implicit file/network/clock access in ordinary expressions; no silent coercion; bounded steps, call depth and collections. See [runtime limits](docs/RUNTIME_PLATFORM.md).\n\n## Static type analysis\n\nThe optional `reaper typecheck program.rpr` command runs conservative type inference over the existing AST. It checks supported numeric and text operators, collection indexes and iteration, mutable bindings, and known call arity. Unknown values at module and host boundaries remain `Any`. This is a first semantic-analysis slice, not yet a complete sound type system with source annotations, user generics, null-flow refinement or exhaustive pattern matching. See [Polyglot capability layer](docs/POLYGLOT_CAPABILITY_LAYER.md) for the capability map and implementation status.

## Linguistic System v1

The native C17 core includes a read-only concept catalogue for language systems, natural/constructed/formal languages, spoken/written/signed modalities, dialects and other varieties, expressions, discourse, lexical resources, symbolic codes and communication protocols. See [Linguistic System v1](docs/LINGUISTIC_SYSTEM_V1.md). Its catalogue API is implemented; .rpr built-ins, parsing of natural language, translation and speech processing are not claimed.

## Integrated product layer

Reaper includes eighteen in-process product services, exposed through `reaper --products`, `reaper --product-info Dropaul`, and the Reaper Studio **Внутренние продукты** menu. The workflow product's canonical name is **Dropaul**. Product services use the Python reference runtime; C17 parity is not claimed.

## Backend selection

```sh
reaper program.rpr --backend=py
reaper program.rpr --backend=native
reaper program.rpr --backend=auto
reaper program.rpr --backend=auto --allow-fallback
```

`auto` only falls back after an unsupported native compilation or unavailable native toolchain, and only when `--allow-fallback` is explicit. Native runtime failures are never hidden by retrying the program in Python. The `--engine=vm` option remains the direct bytecode-VM selector.

## Native AOT subset

The experimental AOT compiler accepts scalar bindings, top-level integer functions, `yield`, `emit`, `when`/`otherwise`, `loop while`, checked i64 arithmetic, comparisons, booleans, and simple strings. It emits portable C17 and uses an installed GCC/Clang-compatible toolchain to build a host executable:

```sh
python -m reaper program.rpr --emit-c program.c
python -m reaper program.rpr --native program
```

Lists, `each`, collection pipelines, closures, modules, decimals, `nothing`, dynamic dispatch, async/effects, and arbitrary FFI are deliberately outside this first native slice. Those constructs are specified by Semantic Core v1; the Python runtime currently provides their executable compatibility path until another implementation passes the relevant conformance cases. The C17 MMIO adapter validates descriptors and capability grants through a host-supplied bus; it does not map physical memory. QCS remains a separate validation frontend. See [Native AOT Compiler](docs/NATIVE_COMPILER.md) and [Hardware Language](docs/HARDWARE_LANGUAGE.md).


## GodRa - keyboard-first mathematical source

GodRa .gdr has one canonical ASCII spelling. Use ordinary English keywords, ASCII identifiers and standard operators; UTF-8 is available in strings and comments.

    section nijenhuis.geometry
    make N : End(T(M)) := op{ X -> A * X }
    check torsion(N) == 0
    make P(lambda) := N - lambda * I
    check compatible(P, pi)

Run the syntax-only checker with:

    reaper-godra examples/godra_nijenhuis.gdr

The checker validates syntax and bounded source structure only. It does not execute programs or prove mathematical identities. Symbolic v0.1 source forms are no longer accepted; see docs/GODRA_LANGUAGE_SPEC.md.

## System intrinsic backend v1

The native C17 backend now exposes a versioned catalogue and resolver for fifty
compiler/system intrinsic contracts. It validates value/type arity, target
profiles, effects and explicit capability grants, then returns a backend plan.
The catalogue routes filesystem/process/clock/thread operations to the existing
ReaperSystemHost ABI and low-level memory operations to the Pytyliki boundary.
It does not claim full source-level lowering or machine-code emission. See
[System Intrinsic Backend v1](docs/SYSTEM_INTRINSICS_BACKEND_V1.md).


## Void-Script-derived systems operators — proposal only

The Void-Script bridge defines a staged, type-safe path for fixed-width bitwise operators, shifts and lazy `Option<T>` coalescing while keeping `::` as Reaper's only canonical pipeline operator. It explicitly excludes raw numeric-address dereferencing, ambient globals and punctuation-based privilege/control-flow escapes. **The proposal does not change the implemented grammar or claim that these operators are executable yet.** See [Void-Script Integration into Reaper v1](docs/VOID_SCRIPT_REAPER_INTEGRATION_V1.md) for the source mapping, typed IR/backend requirements and implementation gates.

## Ivan-VHS federation

The four project languages interoperate through versioned source, diagnostics, artifact, capability and build contracts while retaining their own grammars and IRs. See the [four-language federation specification](docs/LANGUAGE_FEDERATION_4X_V1.md), the [machine-readable federation registry](federation/language-federation.v1.json) and this repository's [language profile](federation/language-profile.v1.json).
