![Ivan-VHS / Reaper](assets/ivan-vhs-brand.svg)

# Reaper

**A systems language with semantics you can inspect.**

Reaper is a systems-programming language and local toolchain built around its own `.rpr` source format. It combines a dedicated frontend, source diagnostics, a normative Semantic Core, a bytecode VM and an experimental native C17 path. The language contract—not an individual runtime—defines what a program means.

**For:** compiler engineers, systems programmers and tool builders who need explicit types, effects, execution boundaries and reproducible behavior.

**Core loop:** `Write → Check → Execute → Verify`

[Language features](docs/FEATURES.md) · [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md) · [Conformance corpus](conformance/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Studio / IDE](docs/REAPER_IDE.md) · [Language + Studio target](docs/REAPER_LANGUAGE_STUDIO_PRODUCTIZATION_V1_RU.md)

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [简体中文](README.zh-CN.md)

---

## What Reaper gives you

- **A real source language.** Write `.rpr` programs with a dedicated lexer, parser and source-aware diagnostics.
- **Defined semantics.** Semantic Core v1, its machine-readable contract, grammar profile and conformance corpus are the normative sources for the supported language slice.
- **A separate bytecode path.** Inspect and execute programs through the Reaper bytecode VM.
- **A practical local workflow.** Use the CLI, REPL and the Windows Studio foundation; standard-input/output LSP and DAP services provide editor integration.
- **A native systems direction.** The C17 AOT path covers an explicit subset. It is not yet a complete, parity-verified backend.

## Implementation status

| Area | Status | What that means |
|---|---|---|
| Semantic baseline, supported reference execution, bytecode VM, module loading and bounded resource accounting | `DONE` | Verified only for the documented language slice |
| Native C17 AOT, shared Typed AST → verified IR pipeline, self-hosting and full LSP/DAP semantic integration | `PARTIAL` | Subsets or structural contracts; no full parity claim |
| Deterministic package manager and complete self-hosted compiler pipeline | `MISSING` | Not shipped |

The Python tree-walk runtime is a compatibility/reference implementation and differential oracle—not the definition of Reaper semantics. The VM and native compiler are distinct execution paths. A passing seed corpus does not establish complete language coverage or backend equivalence. See the [migration roadmap](docs/REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md).

## Run the retained reference harness

The commands below exercise the retained Python tree-walk compatibility implementation for the supported language slice. It is a temporary differential oracle—not the semantic authority, production runtime or a dependency for new Reaper work. The native C17 AOT path is still partial, so this repository does not claim a complete production-ready native runtime.

Keep language semantics anchored in the versioned Semantic Core and conformance corpus. New runtime/compiler work belongs in the native Reaper implementation and its verified interfaces, not in extensions to the Python reference harness.

Requirements for this retained harness: Python 3.10–3.12. Native compiler work: CMake 3.16+ and a C17 compiler. Optional compatibility tooling: Node.js 22/24. The Windows Studio foundation requires Tkinter.

```sh
python -m venv .venv
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper examples/flow.rpr
```

Open the REPL or Studio foundation:

```sh
python -m reaper --repl
python reaper_desktop.py
```

Run the reference-runtime tests:

```sh
python -m unittest discover -s tests -v
```

These commands exercise the current reference workflow; they do not imply native AOT parity.

Run the full sequential repository verification, native build, IDE protocol checks, conformance suite, examples and package validation:

```sh
bash scripts/verify-all.sh
# or: make verify-all
```

The report, stage logs, native build and wheel are written to `build/verify-all/`. The current verification still runs the retained Python/Node compatibility tools; this is a migration-era test harness, not the target Reaper runtime.

## Language and architecture

Start with the [feature map](docs/FEATURES.md), then read the [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) and [conformance corpus](conformance/README.md). The [compiler pipeline](docs/COMPILER_PIPELINE_V1.md), [dependency-first flow](docs/DEPENDENCY_FIRST_FLOW_V1.md), [hardware language](docs/HARDWARE_LANGUAGE.md) and [documentation index](docs/README.md) explain the wider architecture.

The [Stream Processing profile](docs/REAPER_STREAM_PROCESSING_V1.md) is a specified proposal; it must not be read as a claim that every proposed primitive is shipped.

## FAQ

**What defines Reaper behavior?** The versioned Semantic Core, grammar and conformance contract. Runtime behavior must conform to them.

**Is the native compiler complete?** No. C17 AOT supports a bounded subset; full backend parity and the shared verified IR pipeline remain open.

**Is Reaper just a scripting wrapper?** No. It defines its own source language and semantic contract. Compatibility tools are implementation paths, not the language definition.

## Engineering principles

Explicit semantics. Inspectable execution. Versioned interfaces. Bounded effects. No claim beyond evidence.

Read [CONTRIBUTING.md](CONTRIBUTING.md) before contributing. Security reports belong in [SECURITY.md](SECURITY.md). Reaper is distributed under the [Apache-2.0 License](LICENSE).
