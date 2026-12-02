![Ivan-VHS / Reaper](assets/ivan-vhs-brand.svg)

# Reaper

**A systems language with semantics you can inspect.**

Reaper is a systems-programming language and local toolchain built around its own `.rpr` source format. It combines a dedicated frontend, source diagnostics, a normative Semantic Core, a bytecode VM and an experimental native C17 path. The language contract—not an individual runtime—defines what a program means.

**For:** compiler engineers, systems programmers and tool builders who need explicit types, effects, execution boundaries and reproducible behavior.

**Core loop:** `Write → Check → Execute → Verify`

[Language features](docs/FEATURES.md) · [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md) · [Conformance corpus](conformance/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Studio / IDE](docs/REAPER_IDE.md)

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

- LANGUAGE.md — language design, syntax and runtime limits.
- docs/ARCHITECTURE.md — implementation layers and product boundaries.
- docs/ARCHITECTURE_66.md — 66 enforceable autonomy, modularity and safety requirements.
- docs/AETHER_ANAS_ROADMAP.md — staged AETHER-ANAS integration plan with explicit implementation status and acceptance gates.
- docs/CONSTITUTION_666_PROFILE.md — project-specific application of all six sections and 666 constitutional rules, with conformance states and staged implementation.
- docs/ANATIDAE_CONSTITUTION.md — the Constitution of the Ducks, ten renunciations, twelve commandments, all 66 engineering laws, and the twelve supplemental models (Russian).
- docs/AETHER_ANAS_ROADMAP.md — staged architecture, validation gates and implementation milestones.
- examples/ — runnable programs.
- tests/ — conformance, boundary and runtime tests.

These commands exercise the current reference workflow; they do not imply native AOT parity.

## Language and architecture

Reaper starts with a small, executable core. Static type checking, explicit effect types, safe foreign-function boundaries, bytecode/native backends, structured concurrency, semantic graph tooling, package management, and self-hosting are future milestones. GPU and distributed execution will only be claimed after actual backends and conformance tests exist. See the [AETHER-ANAS integration roadmap](docs/AETHER_ANAS_ROADMAP.md) for the staged design and acceptance gates.

The [Constitution of the Ducks and Absolute Novelty Manifesto](docs/ANATIDAE_CONSTITUTION.md) defines the target principles and their current conformance status. The [AETHER-ANAS roadmap](docs/AETHER_ANAS_ROADMAP.md) records the staged implementation path. Neither document turns planned features into current runtime guarantees.

## License

## FAQ

**What defines Reaper behavior?** The versioned Semantic Core, grammar and conformance contract. Runtime behavior must conform to them.

**Is the native compiler complete?** No. C17 AOT supports a bounded subset; full backend parity and the shared verified IR pipeline remain open.

**Is Reaper just a scripting wrapper?** No. It defines its own source language and semantic contract. Compatibility tools are implementation paths, not the language definition.

## Engineering principles

Explicit semantics. Inspectable execution. Versioned interfaces. Bounded effects. No claim beyond evidence.

Read [CONTRIBUTING.md](CONTRIBUTING.md) before contributing. Security reports belong in [SECURITY.md](SECURITY.md). Reaper is distributed under the [Apache-2.0 License](LICENSE).
