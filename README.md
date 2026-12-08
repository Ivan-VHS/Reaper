# Reaper — flow-first systems programming language and developer IDE

> A typed, contract-oriented language for explicit data flow, inspectable effects and verifiable execution across reference and native compiler paths.

[![Reaper CI](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml)
[![Desktop Build](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml)
[![CodeQL](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml)

Reaper is a flow-first systems programming language with its own .rpr source syntax, Semantic Core, parser, diagnostics, execution tools and Reaper Studio developer environment. It targets engineers who need explicit data movement, typed operations, declared effects and evidence-backed compiler behavior—not a new name for a host-language script.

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

<sub>Studio design concept. It illustrates the intended editor hierarchy; it is not a live capture or proof of complete IDE, compiler or backend parity.</sub>

<p align="center"><img src="assets/screenshots/reaper-studio.png" alt="Saved Windows screenshot of Reaper Studio with a source editor, toolbar, execution and debugging controls" width="100%"></p>

<sub>Saved native application capture committed on 2026-11-21. The live-capture workflow is linked from <a href="https://github.com/Ivan-VHS/Reaper/actions/workflows/readme-screenshots.yml">README screenshot automation</a>; this saved image is not a capture of the current commit.</sub>

## Language contract

A Reaper program is a typed flow whose stages, values, state transitions and effects are inspectable. The language contract is defined by the Semantic Core and conformance corpus; an implementation is compatible only for the cases it has actually verified.

- **Flow composition:** the :: operator makes data movement and stage order explicit.
- **Typed semantics:** supported source forms and behavior are defined independently of a particular runtime.
- **Contracts and invariants:** preconditions, postconditions and state invariants are part of program behavior.
- **Explicit effects:** I/O, state and privileged operations require declared contracts and an owner.
- **Source-aware diagnostics:** stable diagnostic identity and source locations support editor and automation tooling.
- **Conformance-driven backends:** tree-walk, VM and C17 paths earn claims through tests rather than inheriting parity by name.

## Toolchain and current maturity

| Surface | Current boundary |
|---|---|
| Lexer, parser, semantic contracts and diagnostics | Implemented supported language slice, defined by the Semantic Core |
| CLI, REPL, Reaper Studio, LSP and DAP | Available with feature coverage tracked independently |
| Bytecode VM and typed IR | In progress; only verified stages are execution guarantees |
| Native C17 compiler/runtime | Partial compiler slice; not full language, object, ABI or runtime parity |
| VOLT//15 native backend | Implemented subset with intrinsic-gated runtime ABI |
| Hardware services and target-qualified backends | Not complete; specifications and manifests are not hardware execution evidence |

## Build and verify

**Requirements:** Python 3.10+, CMake, a C17-capable compiler and Git.

Install the editable package and open the Studio application:

Install and open Reaper Studio from a source checkout:

    python -m pip install -e .
    reaper-studio

Run the repository verification entry point:

~~~sh
make verify-all
~~~

The canonical source example is [examples/flow.rpr](examples/flow.rpr). It demonstrates craft declarations, yield, make, flow composition and explicit iteration:

A small flow-language example:

    craft double(value) {
        yield value * 2
    }

    make values := [1, 2, 3, 4, 5]
    make doubled := values :: map(double)
    emit doubled

The current mainline CI and live-capture path have recently reported failures. A command in this README is a documented entry point, not a claim that the current mainline is green. Check the CI badge and run logs before relying on a compiler or backend result.

## Reaper Studio and developer UI

The Studio interface provides an editor-first workspace for source files, semantic inspection, diagnostics, build output, tests, debugging and terminal workflows. The vector design concept shows the intended information hierarchy; the saved Windows screenshot shows a real, earlier application session.

Reaper Studio does not make every compiler stage complete. UI availability, source-language support, backend parity and privileged effects are tracked as separate maturity claims.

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

- A successful test run proves only the tested source forms, inputs and backend path.
- A C17 build does not imply complete .rpr support, object/ABI compatibility or operating-system execution.
- DABI64 and processor-facing operations need independent contracts and target-specific evidence.
- Proposals, catalogues, roadmaps and generated editor surfaces are not proof that a feature ships.

See [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md), [feature matrix](docs/FEATURES.md), [conformance corpus](conformance/README.md), [compiler pipeline](docs/COMPILER_PIPELINE_V1.md) and [Studio guide](docs/REAPER_IDE.md).

Read [CONTRIBUTING.md](CONTRIBUTING.md) before changing syntax, semantics, IR, runtime or backends. Report vulnerabilities through [SECURITY.md](SECURITY.md). Reaper is distributed under [Apache-2.0](LICENSE).