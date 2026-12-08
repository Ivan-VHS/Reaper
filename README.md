# Reaper — Flow-First Systems Language

**Make execution explicit. Give every effect a contract. Verify semantics before trusting a backend.**

Reaper is a flow-first systems language with its own source syntax (`.rpr`), language semantics, diagnostics and developer tooling. It is designed around typed operations, explicit effects, invariants and inspectable execution—not around disguising a host-language script as a new language.

The language definition lives in the Semantic Core and its conformance corpus. Compiler prototypes, reference tools and editor surfaces are implementation paths; none of them independently defines the language.

**Ukrainian coding:** Reaper also provides the **KA (Код українською)** source profile for `.ka` files, with Ukrainian keywords, Unicode identifiers and `uk` diagnostics. KA maps to the same canonical Reaper grammar and semantics; `.rpr` compatibility is unchanged. See the [KA profile](docs/KA_UKRAINIAN_CODING_PROFILE_V1.md) and [runnable example](examples/ka_basics.ka).

## KA — код українською

KA дає змогу писати програми українською: `нехай`, `функція`, `повернути`, `вивести`, а також використовувати українські назви змінних і функцій (`сума`, `значення`, `обчислити`). Файли `.ka` автоматично отримують українську локаль діагностик. Синтаксис KA працює на спільному ядрі Reaper й не змінює значення оператора `::`.

```ka
нехай число := 21
функція подвоїти(значення) {
    повернути значення * 2
}
вивести подвоїти(число)
```

Докладно: [профіль KA](docs/KA_UKRAINIAN_CODING_PROFILE_V1.md) · [приклад `.ka`](examples/ka_basics.ka) · [реєстр українських ключових слів](language/ka_keyword_aliases.json).

<p align="center"><img src="assets/reaper-hero.svg" alt="Reaper flow-first systems language and verified execution pipeline" width="100%"></p>

## Studio visual preview

<p align="center"><img src="assets/readme/screenshots/workbench-preview.svg" alt="Reaper Studio vector preview with enlarged source editor, semantic inspector, flow graph and diagnostics" width="100%"></p>

<sub>Visual design concept for the Studio workbench; it is not evidence of full IDE, compiler or backend feature completeness.</sub>

[Visual system 1993–2026](docs/INFERNAL_VISUAL_SYSTEM.md) · [Technical Atlas design standard](https://github.com/Ivan-VHS/DAK/blob/main/docs/TECHNICAL_ATLAS_VISUAL_SYSTEM_V1.md) · [Build and verify](#build-and-verify) · [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) · [Language features](docs/FEATURES.md) · [Conformance corpus](conformance/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Studio / IDE](docs/REAPER_IDE.md) · [Documentation index](docs/README.md)

## Language contract

Reaper treats a program as a typed flow whose operations, state transitions and effects can be inspected and checked. Core design elements include:

- **Flow-oriented composition.** Pipelines make data movement and stage ordering explicit.
- **Typed semantics.** The Semantic Core defines the supported source forms and their meaning independently of one implementation.
- **Contracts and invariants.** Preconditions, postconditions and invariant checks are part of program behavior, not informal comments.
- **Explicit effects and boundaries.** State, I/O and privileged operations require defined ownership and declared contracts.
- **Source-aware diagnostics.** Errors retain locations and structured diagnostic identity.
- **Conformance before parity claims.** A backend is compatible only for the cases actually covered by the conformance corpus.

## Toolchain and current maturity

| Surface | Current status | Boundary |
|---|---|---|
| Source language, lexer/parser, semantic contracts and diagnostics | **IMPLEMENTED** | The normative supported slice is defined by the Semantic Core and conformance data |
| CLI, REPL, Windows Studio foundation, LSP and DAP services | **PARTIAL / AVAILABLE** | Developer surfaces exist; their feature coverage is tracked separately |
| Native C17 compiler/runtime path | **PARTIAL** | Reaper-authored linear and CFG compiler slice; when/otherwise, loop while, verified multi-block IR and host C17 source emission are in the current candidate scope; not full language, object/ABI or runtime parity |
| VOLT//15 native backend | **IMPLEMENTED SLICE** | Fifteen native handlers and an intrinsic-gated runtime ABI; general `.rpr` source lowering is not yet available |
| Bytecode VM and typed IR pipeline | **IN PROGRESS** | Only documented and verified stages should be treated as executable guarantees |
| Privileged hardware services and target-qualified backends | **NOT COMPLETE** | A prototype, manifest or policy declaration is not hardware execution evidence |
| Jora application scaffolding and product catalogs | **PARTIAL / SPECIFICATION** | Scaffolding and catalogs do not imply installable, complete editors |

A legacy/reference execution path remains in the repository for compatibility and bootstrap work. It is not the normative language definition or the production runtime authority. Production semantics are governed by Reaper's own specifications and conformance evidence; the native implementation must earn parity through tests rather than inherit it by assertion.

## Build and verify

Use the repository's combined verification entry point:

```sh
make verify-all
```

It runs the configured reference/compatibility checks and native CTest suite. For the language contract, begin with the [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) and run the relevant [conformance corpus](conformance/README.md). A successful test run proves only the tested cases; it does not certify untested backends or privileged effects.

## Reaper Studio and developer UI

Reaper Studio uses the shared [Technical Atlas visual standard](https://github.com/Ivan-VHS/DAK/blob/main/docs/TECHNICAL_ATLAS_VISUAL_SYSTEM_V1.md) as a presentation contract while keeping source editing, diagnostics, execution output and debugger context in their existing editor-first hierarchy. The vector preview above uses enlarged typography for readability; it is a design concept, not a live application capture or a claim that every compiler stage and backend is complete.

The terminal and toolchain illustrations below remain supplemental previews.

![Reaper terminal preview](assets/reaper-terminal-preview.svg)

![Reaper toolchain preview](assets/reaper-toolchain-preview.svg)

## Architecture map

| Concern | Canonical reference |
|---|---|
| Source syntax, types and semantics | [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md) |
| Supported features and limitations | [Feature matrix](docs/FEATURES.md) |
| Conformance cases and expected behavior | [Conformance corpus](conformance/README.md) |
| Compiler/runtime stage ownership | [Architecture](docs/ARCHITECTURE.md) |
| Reaper-authored CFG compiler and host C17 candidate profile | [Compiler pipeline](docs/COMPILER_PIPELINE_V1.md) · [Release candidate scope](docs/REAPER_COMPILER_RELEASE_CANDIDATE_V1.md) |
| Execution evidence and stage traces | [Execution Trace v1](docs/REAPER_EXECUTION_TRACE_V1.md) |
| Windows developer environment | [Studio / IDE](docs/REAPER_IDE.md) · [Studio Adaptive Experience v1](docs/STUDIO_ADAPTIVE_EXPERIENCE_V1.md) |
| Architectural decisions | [ADRs](docs/adr/README.md) |
| VOLT//15 native runtime/backend | [Backend integration](docs/VOLT15_REAPER_INTEGRATION.md) · [Intrinsic catalogue](docs/SYSTEM_INTRINSICS_BACKEND_V1.md) |
| DAK desktop/mobile policy slice (reference runtime + VM; not a native OS) | [Cross-platform policy v1](docs/DAK_CROSS_PLATFORM_RUNTIME_V1.md) · [Reaper source modules](targets/dak/) |

## Engineering boundaries

- Reaper's semantics are not defined by a Python, C17 or JavaScript reference implementation.
- Native backend support is limited to the verified subset; do not claim complete language parity without conformance evidence.
- DABI64, processor services and hardware operations require their own versioned contracts, implementation and target-specific verification.
- Proposals, manifests, catalogs and roadmaps describe intended structure; they are not proof that a feature ships.

Read [CONTRIBUTING.md](CONTRIBUTING.md) before changing syntax, semantics, IR, runtime or backends. Report vulnerabilities through [SECURITY.md](SECURITY.md). Reaper is distributed under the [Apache-2.0 License](LICENSE).

**Explicit semantics. Inspectable execution. Versioned contracts. No claim beyond evidence.**
