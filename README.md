![Ivan-VHS / Reaper](assets/ivan-vhs-brand.svg)

# Reaper

**A systems language that keeps the machine in view.**

Reaper is a systems-programming language and local developer environment for writing, inspecting and evolving software close to runtime and hardware boundaries. It brings its own `.rpr` source language, diagnostics, reference execution, a bytecode VM and an experimental native compiler path together—with a separate, honest maturity boundary for each.

**Best for:** systems programmers, compiler engineers and tool builders who want expressive language design without hiding execution semantics.

**Signature workflow:** `Write → Inspect → Execute`

- Write `.rpr` programs with a dedicated lexer, parser and source diagnostics.
- Explore reference execution, the bytecode VM and editor workflows; native AOT remains a partial track.
- Connect tools through explicit, versioned contracts instead of implicit effects.

[Project quality contract](docs/PROJECT_QUALITY_V1.md) · [Language features](docs/FEATURES.md) · [Полная спецификация языка](docs/REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md) · [Stream Processing profile](docs/REAPER_STREAM_PROCESSING_V1.md) (specified proposal) · [Architecture](docs/ARCHITECTURE.md) · [Studio and IDE](docs/REAPER_IDE.md)

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

---

## Semantic authority and implementation status

The normative behavior of the currently supported `.rpr` language slice is defined by the [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md), its machine-readable contract, the grammar profile and the versioned [conformance corpus](conformance/README.md). Implementations must conform to these sources; their current behavior does not redefine the language.

The Python tree-walk runtime is a temporary executable compatibility implementation and differential oracle, not the language authority or the intended permanent runtime dependency. The bytecode VM is a separate execution path. The native C17 AOT compiler supports only an explicit subset. Typed AST/IR schemas and validators exist, but a shared Typed AST → verified IR → backend pipeline is not complete; self-hosting and package management also remain unfinished. A passing seed corpus is not whole-language coverage or full backend parity.

| Area | Status | Scope |
|---|---|---|
| Semantic baseline for the supported language slice, reference execution, bytecode VM, module loading and bounded resource accounting | `DONE` | The documented and tested subset only |
| Native C17 AOT, self-hosting frontend, Typed AST/IR pipeline and LSP/DAP semantic integration | `PARTIAL` | Subset implementations or structural contracts; full parity is not claimed |
| Deterministic package manager and complete self-hosted compiler pipeline | `MISSING` | Not shipped in this repository |

`DONE` requires implementation and relevant verification. `PARTIAL` means only the stated slice is delivered. `STUB` means placeholder behavior, `MISSING` means absent, and `DEPRECATED` means superseded. See the [Semantic Core migration roadmap](docs/REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md).

## A language, not just another tool

- **A distinct source language.** Reaper includes its own lexer, parser, source diagnostics and reference runtime for .rpr programs.
- **A practical developer loop.** Use the CLI, REPL and Windows Studio foundation to write, inspect and iterate locally.
- **Editor integration.** Standard-input/output LSP and DAP services connect language intelligence and debugging workflows to compatible editors.
- **Native systems direction.** An experimental C17 implementation explores a native compiler path alongside the reference runtime; feature parity is not yet complete.
- **External runtime boundaries.** NOO TAH delegates JavaScript execution to the official Node.js runtime rather than silently embedding a substitute.
- **Composable application tooling.** Jora scaffolding explores how capabilities can be assembled into focused applications.
- **Research extensions.** HARVEST defines versioned domain modules for creative research, evidence tracking, audio annotations and collaboration analysis.

## Designed for visible semantics

Reaper is being shaped for systems work where types, diagnostics, runtime behavior and hardware boundaries matter. The reference implementation and native track are separate, explicit paths; an experimental native component is not presented as full parity. Hardware-facing services and privileged operations require their own contracts and implementation.

## Try Reaper

**Reference runtime:** Python 3.10–3.12. **Optional compatibility tooling:** Node.js 22/24. **Native track:** CMake 3.16+ and a C17 compiler. Windows Studio requires Tkinter.

~~~sh
python -m venv .venv
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
~~~

Open the Studio foundation or interactive REPL:

~~~sh
python reaper_desktop.py
python -m reaper --repl
~~~

Run the reference-runtime tests:

~~~sh
python -m unittest discover -s tests -v
~~~

## Explore the language

[Features](docs/FEATURES.md) · [Полная спецификация языка](docs/REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md) · [Architecture](docs/ARCHITECTURE.md) · [Dependency-first flow](docs/DEPENDENCY_FIRST_FLOW_V1.md) · [Hardware language](docs/HARDWARE_LANGUAGE.md) · [Studio and IDE](docs/REAPER_IDE.md) · [Kora standard library](docs/KORA.md) · [NOO TAH runtime bridge](docs/NOO_TAH.md) · [Documentation index](docs/README.md)

For Jora and the research extensions, see [Jora application factory](docs/JORA_APPLICATION_FACTORY.md) and [HARVEST integration](docs/HARVEST_REAPER_INTEGRATION.md).

## The engineering promise

Make behavior inspectable. Make boundaries explicit. Keep reference and native execution honest. Prefer composable contracts over hidden magic.

Read [CONTRIBUTING.md](CONTRIBUTING.md) before contributing. Security reports belong in [SECURITY.md](SECURITY.md). Reaper is distributed under the [Apache-2.0 License](LICENSE).

