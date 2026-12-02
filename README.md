# Reaper — Systems Language & Workbench


## 🧸 Kids’ Corner

**What is this?** Reaper is a programming language: you write clear instructions, and its tools check or run them.

**How do I use it?** Reaper is moving to a Reaper-only self-hosted toolchain. The native bootstrap is not yet published; see the [Reaper-only self-hosting decision](docs/REAPER_ONLY_SELF_HOSTING_V1_RU.md) before using legacy commands.

**Status:** Reaper-native self-host source exists across 73 selfhost/*.rpr files, including lexer, parser, typed IR, verifier and compiler-pipeline slices. The complete Reaper bootstrap, production VM, native CLI, Reaper-authored LSP/Studio and clean self-hosting cycle are not yet complete. Python implementation files remain as frozen migration debt and are not the target architecture.

[Language features](docs/FEATURES.md) · [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md) · [Execution Trace v1](docs/REAPER_EXECUTION_TRACE_V1.md) · [Conformance corpus](conformance/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Studio / IDE](docs/REAPER_IDE.md)

[Project quality contract](docs/PROJECT_QUALITY_V1.md) · [Language features](docs/FEATURES.md) · [Полная спецификация языка](docs/REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md) · [Stream Processing profile](docs/REAPER_STREAM_PROCESSING_V1.md) (specified proposal) · [Architecture](docs/ARCHITECTURE.md) · [Studio and IDE](docs/REAPER_IDE.md)

The project is being consolidated around one source language, Reaper-owned semantics and a Reaper-authored toolchain. A single workspace can move from writing a program to checking its syntax, exploring its behavior and connecting language tooling.

- Processor Engineering Platform v1: project/target manifests, Typed Registry checks, read-only Pytyliki CPU/ISA evidence and the current scalar-C17 host AOT workbench slice. Target-specific code generation and privileged processor operations are not claimed.
- Processor Fabric import v1: local-only Pytyliki evidence import with digest/generation/byte-span checks and a Reaper-verified typed SemanticGraph sidecar. This does not emit legacy stack VM bytecode or perform hardware effects.
- Processor backends v1: five independently tested bounded C17 prototypes — a structured RV32I encoder, flat-image linker, subset emulator, combinational SystemVerilog emitter and Boolean equivalence checker. They are not full target-qualified toolchains.
- Reaper source language, Reaper-authored lexer/parser/compiler slices and diagnostics contracts.
- CLI, REPL, Windows Studio foundation, LSP and DAP services.
- Experimental native C17 prototypes are not the production Reaper compiler/runtime; native mechanisms belong behind the Pytyliki/DABI64 boundary.
- NOO TAH delegates JavaScript execution to the official Node.js runtime.
- Jora application scaffolding and capability composition; catalog packs remain specifications, not installable editors.

- **A real source language.** Write `.rpr` programs with a dedicated lexer, parser and source-aware diagnostics.
- **Defined semantics.** Semantic Core v1, its machine-readable contract, grammar profile and conformance corpus are the normative sources for the supported language slice.
- **Record source-mapped toolchain evidence.** The native C17 Execution Trace records ordered compiler/runtime stage events; automatic frontend, VM and backend emission hooks remain a separate integration task.
- **A separate bytecode path.** Inspect and execute programs through the Reaper bytecode VM.
- **A practical local workflow.** Use the CLI, REPL and the Windows Studio foundation; standard-input/output LSP and DAP services provide editor integration.
- **A native systems direction.** The C17 AOT path covers an explicit subset. It is not yet a complete, parity-verified backend.

The normative behavior of the currently supported `.rpr` language slice is defined by the [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md), its machine-readable contract, the grammar profile and the versioned [conformance corpus](conformance/README.md). Implementations must conform to these sources; their current behavior does not redefine the language.

Python is excluded from the Reaper target architecture: it is not a runtime, compatibility oracle, test runner, IDE host or build dependency. The currently tracked Python sources are frozen migration residue and must not receive new Reaper functionality. Reaper semantics, compiler, verified bytecode VM, tooling and conformance execution must be Reaper-authored; Pytyliki supplies only explicit native mechanisms through DABI64. The current self-host source is still a partial slice: a signed Stage 0 bootstrap and two-stage clean rebuild are not yet evidenced. A passing seed corpus is not whole-language coverage or full backend parity.

| Area | Status | Scope |
|---|---|---|
| Semantic Core, grammar and seed conformance for the documented language slice | `DONE` | Specification and fixtures only; this does not claim a complete Reaper-native executable toolchain |
| Reaper-authored frontend/compiler/typed-IR self-host slices | `PARTIAL` | Existing .rpr sources are not yet a complete bootstrap/compiler/VM/toolchain |
| Signed Stage 0, Stage 1 self-build, Stage 2 reproducibility, native Reaper CLI/LSP/Studio and deterministic package manager | `MISSING` | Required before the Python inventory can be removed without losing capability |

`DONE` requires implementation and relevant verification. `PARTIAL` means only the stated slice is delivered. `STUB` means placeholder behavior, `MISSING` means absent, and `DEPRECATED` means superseded. See the [Semantic Core migration roadmap](docs/REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md).

## A language, not just another tool

- **A distinct source language.** Reaper includes its own lexer, parser, source diagnostics and reference runtime for .rpr programs.
- **A practical developer loop.** Use the CLI, REPL and Windows Studio foundation to write, inspect and iterate locally.
- **Editor integration.** Standard-input/output LSP and DAP services connect language intelligence and debugging workflows to compatible editors.
- **Native systems direction.** The experimental C17 backend can reuse integrity-checked builds through the opt-in `--cache-dir`; this accelerates the existing single-file path and does not imply complete feature parity.
- **External runtime boundaries.** NOO TAH delegates JavaScript execution to the official Node.js runtime rather than silently embedding a substitute.
- **Composable application tooling.** Jora scaffolding explores how capabilities can be assembled into focused applications.
- **Research extensions.** HARVEST defines versioned domain modules for creative research, evidence tracking, audio annotations and collaboration analysis.

## Designed for visible semantics

Reaper is being shaped for systems work where types, diagnostics, runtime behavior and hardware boundaries matter. The reference implementation and native track are separate, explicit paths; an experimental native component is not presented as full parity. Hardware-facing services and privileged operations require their own contracts and implementation.

## Try Reaper

**Reaper-only bootstrap: NOT READY.** The repository does not yet publish a signed Stage 0 Reaper compiler/VM or a native Reaper CLI. There is therefore no supported clean-install command to check or execute .rpr source without the retired Python toolchain.

Do not use the historical Python setup, runtime, Studio, LSP/DAP or test commands as the product workflow. They are frozen migration residue, not supported Reaper architecture. The first supported quick-start will be published only after Stage 0 can compile and test Reaper-authored sources on a machine with no Python installation.

## Explore the language

The previous combined verification entry point depended on the Python implementation and is not an accepted Reaper-only verification path. Native Reaper verification will be published with the Stage 0 bootstrap contract.

The historical scripts/verify-all.sh and make verify-all pipeline still depend on Python-based tooling and are frozen as migration residue. They are not the Reaper-only build or test authority and must be replaced by Reaper-authored verification stages before the legacy files are deleted. Reaper-only verification is currently a migration blocker, not a claimed capability.

## Language and architecture

Start with the [feature map](docs/FEATURES.md), then read the [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) and [conformance corpus](conformance/README.md). The [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md), [ADRs](docs/adr/README.md) and [mathematical traceability index](math/README.md) explain source-of-truth and change-control rules. The [Reaper-only self-hosting decision](docs/REAPER_ONLY_SELF_HOSTING_V1_RU.md), [compiler pipeline](docs/COMPILER_PIPELINE_V1.md), [dependency-first flow](docs/DEPENDENCY_FIRST_FLOW_V1.md), [hardware language](docs/HARDWARE_LANGUAGE.md) and [documentation index](docs/README.md) explain the wider architecture.

[HARW v1](docs/HARW_V1.md) defines Reaper's JSON-complete typed value and append-only stream format. Native C17 now provides bounded stream framing, CRC32C verification, a JSON-complete base-value parser, typed scalar constructors, deterministic HARW serialization, guarded JSON export, and transactional JSON/JSONL import/export commands. The C17 stream context now loads dictionary and schema declarations in sequence, resolves references, validates schema-bound events and enforces additive schema evolution. Graph/window/transaction semantics, checkpoints, indexes and compression remain in progress.

The [Stream Processing profile](docs/REAPER_STREAM_PROCESSING_V1.md) is a specified proposal; it must not be read as a claim that every proposed primitive is shipped.

## FAQ

**What defines Reaper behavior?** The versioned Semantic Core, grammar and conformance contract. Runtime behavior must conform to them.

**Is the native compiler complete?** No. C17 AOT supports a bounded subset; full backend parity and the shared verified IR pipeline remain open.

**Is Reaper just a scripting wrapper?** No. It defines its own source language and semantic contract. Compatibility tools are implementation paths, not the language definition.

## Engineering governance

See [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md), [Architecture Decision Records](docs/adr/README.md) and [mathematical traceability](math/README.md) for source-of-truth rules, compiler-stage ownership and algorithm evidence.

The old local verification command depended on the Python implementation and is not an accepted Reaper-only verification path. Native Reaper verification will be published with the Stage 0 bootstrap contract.

## Engineering principles

Explicit semantics. Inspectable execution. Versioned interfaces. Bounded effects. No claim beyond evidence.

Read [CONTRIBUTING.md](CONTRIBUTING.md) before contributing. Security reports belong in [SECURITY.md](SECURITY.md). Reaper is distributed under the [Apache-2.0 License](LICENSE).
