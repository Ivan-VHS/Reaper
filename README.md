# Reaper — Systems Language & Workbench


## 🧸 Kids’ Corner

**What is this?** Reaper is a programming language: you write clear instructions, and its tools check or run them.

**How do I use it?** Start with **Quick start** above. The current reference runtime is Python; the native C17 track is still partial and experimental.

**Status:** the Python reference runtime, CLI/REPL, Windows Studio foundation, stdio LSP/DAP services and a partial native C17 track are present. RFS-01 has a separate bounded v1.0 reference compiler/runtime and native lexer operator coverage; the full native C17 RFS parser and typed-IR lowering remain incomplete. Privileged hardware services are not complete.

[Language features](docs/FEATURES.md) · [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md) · [Execution Trace v1](docs/REAPER_EXECUTION_TRACE_V1.md) · [Conformance corpus](conformance/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Studio / IDE](docs/REAPER_IDE.md)

[Project quality contract](docs/PROJECT_QUALITY_V1.md) · [Language features](docs/FEATURES.md) · [Полная спецификация языка](docs/REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md) · [Stream Processing profile](docs/REAPER_STREAM_PROCESSING_V1.md) (specified proposal) · [Architecture](docs/ARCHITECTURE.md) · [Studio and IDE](docs/REAPER_IDE.md)

The project combines a source language, diagnostics, a reference runtime and familiar developer surfaces. A single workspace can move from writing a program to checking its syntax, exploring its behavior and connecting language tooling.

- Processor Engineering Platform v1: project/target manifests, Typed Registry checks, read-only Pytyliki CPU/ISA evidence and the current scalar-C17 host AOT workbench slice. Target-specific code generation and privileged processor operations are not claimed.
- Processor Fabric import v1: local-only Pytyliki evidence import with digest/generation/byte-span checks and a Reaper-verified typed SemanticGraph sidecar. This does not emit legacy stack VM bytecode or perform hardware effects.
- Processor backends v1: five independently tested bounded C17 prototypes — a structured RV32I encoder, flat-image linker, subset emulator, combinational SystemVerilog emitter and Boolean equivalence checker. They are not full target-qualified toolchains.
- Reaper source language, lexer/parser, reference runtime and diagnostics.
- CLI, REPL, Windows Studio foundation, LSP and DAP services.
- Experimental native C17 implementation; it is not yet feature-equivalent to the reference runtime.
- NOO TAH delegates JavaScript execution to the official Node.js runtime.
- Jora application scaffolding and capability composition; catalog packs remain specifications, not installable editors.

- **A real source language.** Write `.rpr` programs with a dedicated lexer, parser and source-aware diagnostics.
- **Defined semantics.** Semantic Core v1, its machine-readable contract, grammar profile and conformance corpus are the normative sources for the supported language slice.
- **Record source-mapped toolchain evidence.** The native C17 Execution Trace records ordered compiler/runtime stage events; automatic frontend, VM and backend emission hooks remain a separate integration task.
- **A separate bytecode path.** Inspect and execute programs through the Reaper bytecode VM.
- **A practical local workflow.** Use the CLI, REPL and the Windows Studio foundation; standard-input/output LSP and DAP services provide editor integration.
- **A native systems direction.** The C17 AOT path covers an explicit subset. It is not yet a complete, parity-verified backend.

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
- **Native systems direction.** The experimental C17 backend can reuse integrity-checked builds through the opt-in `--cache-dir`; this accelerates the existing single-file path and does not imply complete feature parity.
- **External runtime boundaries.** NOO TAH delegates JavaScript execution to the official Node.js runtime rather than silently embedding a substitute.
- **Composable application tooling.** Jora scaffolding explores how capabilities can be assembled into focused applications.
- **Research extensions.** HARVEST defines versioned domain modules for creative research, evidence tracking, audio annotations and collaboration analysis.

## Reaper-native ecosystem orchestration

The IVHS self-evolving kernel is implemented as Reaper source modules: a 30-profile specialist registry, deterministic task router, evidence and improvement ledgers, task lifecycle gates and typed specialist handoff envelopes. The profile registry and orchestration facade are source-authored in .rpr; they do not introduce a parallel runtime.

See [IVHS Self-Evolving Ecosystem v1](docs/IVHS_SELF_EVOLVING_ECOSYSTEM_V1.md) and the Reaper-native modules under [selfhost](selfhost/). Start with the executable [IVHS orchestration example](examples/ivhs_self_evolving.rpr).

The current implementation creates routes and dispatch envelopes. It does not yet invoke external model instances, provide durable persistence or perform autonomous Git/host mutations. Those require separately authorized and verified adapters.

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

Run the combined local verification entry point (reference-runtime tests plus native CTest):

```sh
make verify
```

The authoritative native targets and build directory are defined by `Makefile` and `CMakeLists.txt`; the Python package/runtime metadata is in `pyproject.toml`.

Run the full sequential repository verification, native build, IDE protocol checks, conformance suite, examples and package validation:

```sh
bash scripts/verify-all.sh
# or: make verify-all
```

The report, stage logs, native build and wheel are written to `build/verify-all/`. The current verification still runs the retained Python/Node compatibility tools; this is a migration-era test harness, not the target Reaper runtime.

## Language and architecture

Start with the [feature map](docs/FEATURES.md), then read the [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) and [conformance corpus](conformance/README.md). The [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md), [ADRs](docs/adr/README.md) and [mathematical traceability index](math/README.md) explain source-of-truth and change-control rules. The [compiler pipeline](docs/COMPILER_PIPELINE_V1.md), [dependency-first flow](docs/DEPENDENCY_FIRST_FLOW_V1.md), [hardware language](docs/HARDWARE_LANGUAGE.md) and [documentation index](docs/README.md) explain the wider architecture.

[HARW v1](docs/HARW_V1.md) defines Reaper's JSON-complete typed value and append-only stream format. Native C17 now provides bounded stream framing, CRC32C verification, a JSON-complete base-value parser, typed scalar constructors, deterministic HARW serialization, guarded JSON export, and transactional JSON/JSONL import/export commands. The C17 stream context now loads dictionary and schema declarations in sequence, resolves references, validates schema-bound events and enforces additive schema evolution. Graph/window/transaction semantics, checkpoints, indexes and compression remain in progress.

The [Stream Processing profile](docs/REAPER_STREAM_PROCESSING_V1.md) is a specified proposal; it must not be read as a claim that every proposed primitive is shipped.

## FAQ

**What defines Reaper behavior?** The versioned Semantic Core, grammar and conformance contract. Runtime behavior must conform to them.

**Is the native compiler complete?** No. C17 AOT supports a bounded subset; full backend parity and the shared verified IR pipeline remain open.

**Is Reaper just a scripting wrapper?** No. It defines its own source language and semantic contract. Compatibility tools are implementation paths, not the language definition.

## Engineering governance

See [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md), [Architecture Decision Records](docs/adr/README.md) and [mathematical traceability](math/README.md) for source-of-truth rules, compiler-stage ownership and algorithm evidence.

Run the combined local verification entry point (reference-runtime tests plus native CTest):

```sh
make verify
```

## Engineering principles

Explicit semantics. Inspectable execution. Versioned interfaces. Bounded effects. No claim beyond evidence.

Read [CONTRIBUTING.md](CONTRIBUTING.md) before contributing. Security reports belong in [SECURITY.md](SECURITY.md). Reaper is distributed under the [Apache-2.0 License](LICENSE).
