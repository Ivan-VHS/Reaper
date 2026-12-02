# REAPER / MOST unified architecture

| Principle | Contract |
|---|---|
| One language | REAPER owns syntax, semantics, types and runtime |
| МОСТ | exact Russian aliases to REAPER tokens only |
| Pipeline | source → tokens → AST → checks → canonical IR → backend |
| Mutability | immutable by default; explicit mutation |
| Ownership | deterministic resource lifecycle; no implicit unsafe memory |
| Arithmetic | checked overflow, explicit wrapping/saturating forms |
| Effects | capability-gated host operations |
| Native target | C17, later standards only after conformance |

Python 0.1 remains the reference until differential tests cover the complete language/CLI. Native parser/IR milestones do not imply a completed compiler.


## Hardware contract

REAPER is an independent, flow-first systems programming language. It keeps its own syntax, identity, small core and explicit data-flow model. It is not a renamed C, Rust, Swift, Python or JavaScript.

The original surface constructs remain part of the compatibility contract:

- `make`: immutable binding by default.
- `vary`: explicitly mutable binding.
- `change`: explicit reassignment.
- `craft` / `yield`: function declaration and result production.
- `when` / `otherwise`, `each`, `loop while`: control flow.
- `::`: left-to-right flow composition.
- Explicit conversions and explicit host effects.

The native C17 implementation is the destination implementation. The Python 0.1 interpreter is a temporary compatibility oracle only; it must not be required to build, test, install or run the final native release. Remove it only after differential parity over the complete language and CLI contract.

## 2. MOST / Мост relationship

МОСТ is not a second language frontend. It is a Russian spelling profile over REAPER: an exact lexical alias table maps approved Russian keywords to existing REAPER keywords. There is one grammar, parser, AST, name resolver, type/effect system, ownership model, Canonical IR, runtime, standard library, ABI and set of backends.

- REAPER owns every language and execution rule.
- МОСТ contributes only exact Russian spellings for existing REAPER keywords and Russian documentation/diagnostic text.
- Ordinary Russian function, variable and module names remain ordinary REAPER identifiers.
- No separate morphology engine, synonym resolver, intent AST, grammar fork, standard library or runtime is allowed.
- Both spellings enter the same REAPER parser and produce the same AST/IR because they represent the same tokens.

No automatic stemming, free-form synonym lookup or probabilistic intent selection occurs during compilation. A Russian spelling may not add a capability or change overload choice, types, effects or execution.

## 3. Canonical compilation pipeline

~~~text
REAPER source ────────────────┐
                              ├─> REAPER lexer/parser/AST
МОСТ source → exact alias map ┘             │
                                            v
                           REAPER name/type/effect checks
                                            │
                             REAPER ownership/regions
                                            │
                                            v
                                  REAPER Canonical IR
                                            │
                             verifier → optimizer passes
                                      ┌─────┴─────┐
                                      v           v
                                Native backend  WASM backend
~~~

The alias map is a lexical compatibility table, not a semantic frontend. After token canonicalization, no МОСТ-specific syntax or metadata reaches the IR. IR remains deterministic, source-mapped, backend-neutral and structurally verifiable. Optimizers preserve observable REAPER semantics.

## 4. Language and safety invariants

1. Static types; immutable bindings by default; explicit mutation.
2. No tracing garbage collector. Ownership, borrowing, regions and linear resources are checked statically before native code generation.
3. Shared borrows may alias; mutable borrows are exclusive.
4. Resource handles are consumed, transferred or deterministically closed exactly once.
5. Unsafe pointer arithmetic, assembly, raw memory and privileged hardware access require explicit unsafe scopes and capabilities.
6. Bounds, integer overflow, division by zero and invalid conversions have specified semantics; no undefined behavior is an accepted language feature.
7. Arithmetic is checked by default; wrapping and saturating operations remain distinct.
8. Effects such as I/O, allocation, mutation, clock, randomness, network, process, shell and hardware access are explicit and capability-gated.
9. Cancellation, budgets, quotas and timeout outcomes are explicit values/errors.
10. No implicit thread creation, ambient authority, hidden allocation or background work.
11. Every allocation has an owner and every public API documents lifetime and failure behavior.
12. Resource quotas are guardrails, not a security sandbox.

## 5. Prior architecture discussions — unified mapping

| Earlier project thread / artifact | Preserved design contribution | Current status boundary |
|---|---|---|
| МОСТ 66 language-formation rules | Readability and consistency guidance for Russian aliases over REAPER | Design guidance only; no separate language semantics |
| MOST 147 registry | First extension catalogue and normalized unique IDs | Backlog; each item needs code/tests |
| REAPER 813 map | Compiler, type, runtime, data, security, tooling and host roadmap | Architecture map, not 813 implementations |
| 666-rule Constitution profile | Conformance labels: Implemented, Partial, Planned, Not applicable | Evaluation framework, not capability count |
| Anatidae Constitution | Six articles, ten renunciations, twelve commandments, 66 engineering laws | Design constitution; scientific metaphors require proof |
| AETHER-ANAS | Semantic IR, strong types/ADTs, effects, ownership, FBIP, structured concurrency, content addressing | Staged roadmap; no speculative scientific formula becomes normative without derivation |
| 20-system engineering programme | Reliability, performance, modularity, diagnostics, value semantics, bounded execution, security, observability | Twenty immutable contracts, not twenty completed systems |
| Reapers / cyclic-runtime architecture | Epoch arenas, effect scopes, typed relays, hot-path profiler, FIFO actors, snapshots, Vanguard health | Earlier Python-hosted prototypes are not proof of native C equivalents |
| Nine-system runtime programme | Citadel, Harvest, Indoctrination, Harbinger, Synthesis, Dragon's Teeth, Dark Space, Sovereign Units, Vanguard mappings | Preserve semantics; port each system to C only with dedicated tests |
| Chinese-proverb engineering crosswalk | Defensive engineering, validation, restraint, observability and failure handling | Engineering guidance, not literal hardware laws |
| Elbrus E2K target profile | Explicit target metadata and future ABI/backend profile | Host recognition is not E2K code generation |
| C17 migration | Native implementation and Python differential compatibility gate | Python removal waits for complete parity |

The earlier runtime prototypes must be treated carefully: Python implementations may establish behavior and test cases, but cannot be relabelled as C17 native memory safety, native concurrency or native code generation.

## 6. Reapers-derived systems architecture

The Reapers / Mass Effect-inspired concepts are engineering metaphors, not lore-dependent runtime behavior:

| Concept | Engineering subsystem | Required invariant |
|---|---|---|
| EpochArena / Harvest | Region and arena allocator | Bounded lifetime, explicit escape rules |
| Effect Context / Indoctrination | Effect/capability context | No ambient authority; revocable scopes |
| Typed Local Relays / Citadel | Typed channels and local message routing | Typed payloads, bounded queues |
| FIFO Actors / Sovereign Units | Actor scheduler | Explicit ordering, cancellation and backpressure |
| Hot Node Profiler / Harbinger | Runtime/compiler profiler and optimizer | Measured overhead; no false JIT claim |
| Semantic IR / Synthesis | Immutable source-mapped compiler IR | Deterministic and independently verified |
| C ABI / Dragon's Teeth | Foreign-function boundary | Explicit ABI, ownership and capability |
| SHA-256 Snapshots / Dark Space | Content-addressed build/cache or state snapshots | Canonical serialization and hash verification |
| Vanguard Monitoring | Health and resource monitoring | Observable limits and deterministic failure states |
| AETHER-ANAS | Dependency graph / system orchestration | Explicit DAG, cycle diagnostics and bounded scheduling |

JIT, distributed transport, supervisor trees, GPU execution, lock-free structures, persistent storage and hardware control remain separate projects until each has a concrete safety model and target-specific acceptance tests.

## 7. Unified feature registries and conformance

The existing registries are preserved and reconciled, not discarded:

- 66 MOST foundation rules: language constitution and semantic invariants.
- 147-feature registry: first extended capability catalogue.
- 813-feature architecture map: broader subsystem and platform roadmap.
- 666-rule Constitution: conformance and engineering evaluation profile.
- 20-system registry: operational engineering contracts.
- 48-point engineering roadmap: crosswalk for syntax, types, errors, memory, runtime, modules, tooling, safety and evolution; this is a requirements map, not a claim of 48 implemented capabilities.
- Additional cognitive/text/data proposals: optional tooling or services, never implicit compiler semantics.

Number ranges are planning identifiers, not promises of completed functions. Before implementation, each feature must have a stable ID, canonical name, owner, dependencies, public contract, types, errors, effects/capabilities, target support, tests, resource budget and status. Duplicate proposals are merged under one canonical ID while preserving aliases and provenance. New keywords are added only when a library API or compiler attribute cannot express the capability cleanly.

Use the statuses Implemented, Partial, Specified, Planned, Verified and Not applicable consistently. A design document alone cannot set a feature to Implemented or Verified.

## 8. Delivery architecture

| Phase | Deliverable | Exit gate |
|---|---|---|
| N0 | C17 build, lexer, diagnostics, CLI | Native build and lexer tests |
| N1 | Parser, owned AST, complete declarations/blocks | Grammar, recovery, fuzz and source-span tests |
| N2 | Typed AST, symbols and REAPER name resolution | Type, symbol and ambiguity tests |
| N3 | Full Canonical IR lowering and verifier | Typed lowering and malformed-IR rejection |
| N4 | Optimizer pipeline | Semantic equivalence, overflow and determinism tests |
| N5 | Ownership, borrow, regions, drop and effects | Negative safety tests and CFG analysis |
| N6 | Native backend and runtime | ABI fixtures and differential behavior suite |
| N7 | WASM/WASI/browser host | Capability boundary and browser conformance |
| N8 | Standard library, package/build system, tooling | Reproducible builds, fuzzing and docs tests |
| N9 | Self-hosting and compatibility freeze | Bootstrap and reproducibility proof |

The existing 147 and 813 maps are mapped onto these phases and subsystem owners; they do not create parallel delivery tracks.

## 9. Current native implementation boundary

On `feat/reaper-most-parser-m1`, the repository contains:

- C17 build, native lexer and token ownership API;
- Pratt expression parser and owned AST;
- small canonical IR model and structural verifier;
- checked signed-i64 constant-folding pass;
- new integer-expression AST-to-IR lowering slice.

The parser handles expressions, not complete modules, declarations or blocks. The current IR supports integer constants, signed-i64 addition and return. The lowerer accepts integer literals and binary `+`, appends a return, preserves source positions and verifies the resulting IR. Identifiers, unary expressions, decimals, strings, booleans, comparisons, calls and flow expressions are rejected by this lowerer until their semantics are implemented.

This is not yet a complete type checker, native compiler, interpreter, ownership checker or WASM runtime. The lowerer is deliberately narrow: it connects actual parser output to the actual verifier without pretending the rest of the language is ready.

## 10. Build and verification contract

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

CI must run native C17 builds and tests on supported compilers. Python differential tests remain temporary compatibility gates, not native build dependencies. A green local test is not a substitute for CI evidence.

## 11. Related source documents

- `docs/MOST_LANGUAGE_SPEC.md`: Russian keyword alias profile over REAPER.
- `docs/MOST_RUSSIAN_66_RULES.md`: 66 readability principles for the Russian REAPER surface.
- `docs/MOST_147_FEATURE_REGISTRY.md`: first extended feature registry.
- `docs/REAPER_813_FEATURE_ARCHITECTURE.md`: expanded subsystem roadmap.
- `docs/MOST_IMPLEMENTATION_STATUS.md`: executable implementation ledger.
- `docs/C_MIGRATION.md`: Python-to-C17 parity and migration gate.
- `docs/REAPER_PARSER_M1.md`: parser milestone contract.
- `docs/AETHER_ANAS_ROADMAP.md`: semantic and runtime evolution.
- `docs/20_SYSTEM_ENHANCEMENTS.md`: twenty engineering contracts.
- `docs/ENGINEERING_48_ROADMAP.md`: 48-point crosswalk, status map and acceptance gates.
- `docs/CONSTITUTION_666_PROFILE.md` and `docs/ANATIDAE_CONSTITUTION.md`: conformance and design constitution.

This document is the integration map. Detailed specifications remain in their owning documents; contradictory status statements must be reconciled in the implementation ledger before a feature is called complete.


## 12. MOST Function Registry 666

Машинный каталог — `language/functions_666.json`, нормативное описание и source crosswalk — `docs/MOST_FUNCTIONS_666.md`. Реестр содержит 147 прежних контрактов и 519 расширений по frontend bridge, types/contracts/math, execution/memory/concurrency, data/codecs, security/resilience и toolchain/testing.

Он не заменяет 66 базовых принципов, 813-feature architecture map, lexical token catalogue или 666-rule Constitution profile. Это слой API/feature traceability. Наличие записи не означает implementation. Python reference runtime, native C17 foundation, Pytyliki C11 и OPlague Python tooling имеют разные execution boundaries.

Семантический контракт прежний: REAPER владеет canonical types and execution; MOST разрешает русские декларации к той же typed AST/IR. Любой внешний API проходит typed binding, capability/effect gate, versioned ABI/schema contract и conformance tests до включения в MOST.
