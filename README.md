# Reaper

> **Product system:** [PRODUCT_SYSTEM.md](PRODUCT_SYSTEM.md)
> **Competitive readiness:** [COMPETITIVE_READINESS.md](COMPETITIVE_READINESS.md) · [Ecosystem program](docs/ECOSYSTEM_COMPETITIVE_READINESS.md)

> **Product naming:** [Ivan-VHS Product Naming Standard](docs/PRODUCT_NAMING_STANDARD.md)

**Главный центр приложения:** [Control Center](control-center/) · [Карта системы](CONTROL_CENTER.md).


![Reaper — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**Visual atlas:** [Identity Profile](docs/visual-atlas/IDENTITY.md) · [Repository Atlas (SVG)](docs/visual-atlas/atlas.svg) · [Tooling Map (SVG)](docs/visual-atlas/TOOLING.svg). · [Studio Tactile Instrument System](docs/REAPER_STUDIO_TACTILE_HYBRID_V1.md) · [Material Instrument Redesign v1.3](docs/REAPER_STUDIO_MATERIAL_REDESIGN_V1.md)

**How do I use it?** Reaper is moving to a Reaper-only self-hosted toolchain. The native bootstrap is not yet published; see the [Reaper-only self-hosting decision](docs/REAPER_ONLY_SELF_HOSTING_V1_RU.md) before using legacy commands.

**Status:** Reaper-native self-host source exists across 73 selfhost/*.rpr files, including lexer, parser, typed IR, verifier and compiler-pipeline slices. The complete Reaper bootstrap, production VM, native CLI, Reaper-authored LSP/Studio and clean self-hosting cycle are not yet complete. Python implementation files remain as frozen migration debt and are not the target architecture.

**Make execution explicit. Give every effect a contract. Verify semantics before trusting a backend.**

[Project quality contract](docs/PROJECT_QUALITY_V1.md) · [Language features](docs/FEATURES.md) · [Полная спецификация языка](docs/REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md) · [Stream Processing profile](docs/REAPER_STREAM_PROCESSING_V1.md) · [Rupture Symbolic Backend](docs/REAPER_RUPTURE_BACKEND_V1.md) (specified proposal) · [Architecture](docs/ARCHITECTURE.md) · [Studio and IDE](docs/REAPER_IDE.md)

The project is being consolidated around one source language, Reaper-owned semantics and a Reaper-authored toolchain. A single workspace can move from writing a program to checking its syntax, exploring its behavior and connecting language tooling.

- Processor Engineering Platform v1: project/target manifests, Typed Registry checks, read-only Pytyliki CPU/ISA evidence and the current scalar-C17 host AOT workbench slice. Target-specific code generation and privileged processor operations are not claimed.
- Processor Fabric import v1: local-only Pytyliki evidence import with digest/generation/byte-span checks and a Reaper-verified typed SemanticGraph sidecar. This does not emit legacy stack VM bytecode or perform hardware effects.
- Processor backends v1: five independently tested bounded C17 prototypes — a structured RV32I encoder, flat-image linker, subset emulator, combinational SystemVerilog emitter and Boolean equivalence checker. They are not full target-qualified toolchains.
- Reaper source language, Reaper-authored lexer/parser/compiler slices and diagnostics contracts.
- CLI, REPL, Windows Studio foundation, LSP and DAP services.
- Experimental native C17 prototypes are not the production Reaper compiler/runtime; native mechanisms belong behind the Pytyliki/DABI64 boundary.
- NOO TAH delegates JavaScript execution to the official Node.js runtime.
- Jora application scaffolding and capability composition; catalog packs remain specifications, not installable editors.


## Reaper Retro — native classic-game workbench

Python is excluded from the Reaper target architecture: it is not a runtime, compatibility oracle, test runner, IDE host or build dependency. The currently tracked Python sources are frozen migration residue and must not receive new Reaper functionality. Reaper semantics, compiler, verified bytecode VM, tooling and conformance execution must be Reaper-authored; Pytyliki supplies only explicit native mechanisms through DABI64. The current self-host source is still a partial slice: a signed Stage 0 bootstrap and two-stage clean rebuild are not yet evidenced. A passing seed corpus is not whole-language coverage or full backend parity.

| Area | Status | Scope |
|---|---|---|
| Semantic Core, grammar and seed conformance for the documented language slice | `DONE` | Specification and fixtures only; this does not claim a complete Reaper-native executable toolchain |
| Reaper-authored frontend/compiler/typed-IR self-host slices | `PARTIAL` | Existing .rpr sources are not yet a complete bootstrap/compiler/VM/toolchain |
| Signed Stage 0, Stage 1 self-build, Stage 2 reproducibility, native Reaper CLI/LSP/Studio and deterministic package manager | `MISSING` | Required before the Python inventory can be removed without losing capability |

Build the native core with the normal CMake build. It is isolated behind the versioned `reaper-retro-c/v1` ABI and does not change Reaper language semantics.

## Desktop application


## Reaper-native ecosystem orchestration

The IVHS self-evolving kernel is implemented as Reaper source modules: a 30-profile specialist registry, deterministic task router, evidence and improvement ledgers, task lifecycle gates and typed specialist handoff envelopes. The profile registry and orchestration facade are source-authored in .rpr; they do not introduce a parallel runtime.

See [IVHS Self-Evolving Ecosystem v1](docs/IVHS_SELF_EVOLVING_ECOSYSTEM_V1.md) and the Reaper-native modules under [selfhost](selfhost/). Start with the executable [IVHS orchestration example](examples/ivhs_self_evolving.rpr).

The current implementation creates routes and dispatch envelopes. It does not yet invoke external model instances, provide durable persistence or perform autonomous Git/host mutations. Those require separately authorized and verified adapters.

## Designed for visible semantics

**456 is Reaper's cognitive execution standard** for registering, composing and governing neurofunctions and automations. Its four execution phases, five orchestration roles and six runtime guarantees are implemented in the reference runtime.

- [456 NeuroFabric v1 — architecture, contracts and API](docs/REAPER_456_NEUROFABRIC_V1.md)
- [Runnable `.rpr` pipeline](examples/neuro456_pipeline.rpr)
- Source API: `stdlib/neuro456.rpr`

**Reaper-only bootstrap: NOT READY.** The repository does not yet publish a signed Stage 0 Reaper compiler/VM or a native Reaper CLI. There is therefore no supported clean-install command to check or execute .rpr source without the retired Python toolchain.

Do not use the historical Python setup, runtime, Studio, LSP/DAP or test commands as the product workflow. They are frozen migration residue, not supported Reaper architecture. The first supported quick-start will be published only after Stage 0 can compile and test Reaper-authored sources on a machine with no Python installation.

Bundled tools are activated in the user's Reaper2 registry without copying their existing program files. External projects are checked out at fixed Git commits; the current ecosystem previews do not provide binary release assets, so source installation must not be confused with a ready-to-run desktop build. See [the Reaper2 implementation and trust boundary](docs/REAPER2_LAUNCHER_V1.md).

The previous combined verification entry point depended on the Python implementation and is not an accepted Reaper-only verification path. Native Reaper verification will be published with the Stage 0 bootstrap contract.

The historical scripts/verify-all.sh and make verify-all pipeline still depend on Python-based tooling and are frozen as migration residue. They are not the Reaper-only build or test authority and must be replaced by Reaper-authored verification stages before the legacy files are deleted. Reaper-only verification is currently a migration blocker, not a claimed capability.

## Modern Style System

Start with the [feature map](docs/FEATURES.md), then read the [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) and [conformance corpus](conformance/README.md). The [engineering governance](docs/ENGINEERING_GOVERNANCE_V1.md), [ADRs](docs/adr/README.md) and [mathematical traceability index](math/README.md) explain source-of-truth and change-control rules. The [Reaper-only self-hosting decision](docs/REAPER_ONLY_SELF_HOSTING_V1_RU.md), [compiler pipeline](docs/COMPILER_PIPELINE_V1.md), [dependency-first flow](docs/DEPENDENCY_FIRST_FLOW_V1.md), [hardware language](docs/HARDWARE_LANGUAGE.md) and [documentation index](docs/README.md) explain the wider architecture.

~~~sh
reaper-format --list-styles
reaper-format examples/flow.rpr --style neo-modern
reaper-format examples/flow.rpr --style minimal --check
reaper-format examples/flow.rpr --style expressive --write
~~~

See [Modern Style System v1](docs/STYLE_SYSTEM_V1.md) and [Formatter and local toolchain](docs/FORMATTER_AND_TOOLCHAIN.md).

## Implementation status

| Surface | Current role | Qualification boundary |
|---|---|---|
| Lexer, parser and semantic checks | Frontend for the supported language slice | Defined by semantic tests and conformance cases |
| Python runtime | Reference execution semantics | Primary behavioral reference |
| CLI and REPL | Check, run, inspect and report | Python package entry points |
| Reaper Studio | Tk desktop IDE for .rpr and .ka | IDE availability does not imply backend parity |
| LSP and DAP | Editor protocol services | Capabilities are tracked separately |
| Native C17 compiler | Checked IR and limited lowering path | Partial; not full language, ABI or runtime parity |
| Reaper UI Runtime v1 | Bounded retained scene, absolute/row/column/grid layout, versioned C renderer ABI, SVG reference output, focus and accessibility metadata | Native scene core implemented; platform adapters and `.rpr` bindings pending |
| VOLT//15 backend | Intrinsic-gated native subset | Not a general-purpose native backend |

The Python tree-walk runtime is retained as a temporary compatibility implementation and differential reference. It is not the normative definition of Reaper and should not be mistaken for the final production runtime. Native implementations must establish compatibility with tests rather than inherit it by assertion.

## Requirements and installation

Run the repository verification entry point from the project root:

## HopeYouRise deterministic runtime integration

The old local verification command depended on the Python implementation and is not an accepted Reaper-only verification path. Native Reaper verification will be published with the Stage 0 bootstrap contract.

Reaper Studio is the developer-facing editing surface. Its shared application chrome follows **MORA**, the Ivan-VHS design system; editor-specific syntax colours, diagnostics, source hierarchy and debugging context remain distinct so that the language stays readable.

## Language evolution profile

Reaper exposes an evidence-backed capability inventory that maps language qualities to actual mechanisms, implementation maturity and scope boundaries. Inspect it with `python -m reaper --language-capabilities`, or search with `python -m reaper --language-capability effects`. The profile distinguishes implemented behavior from partial backends, specified designs and research directions; it does not turn aspirational qualities into unsupported runtime claims. See [Reaper Evolution Profile v1](docs/REAPER_EVOLUTION_PROFILE_V1.md).

## CLI reference

| Command or option | Purpose |
|---|---|
| python -m reaper FILE.rpr | Execute through the reference runtime |
| --check / --lint | Parse and analyze without executing source |
| --syntax-only | Limit checking to lexer and parser validation |
| review-proposal FILE.json [--root DIR] | Validate a bounded improvement proposal; optional local HEAD and source-digest verification |
| --engine treewalk / --engine vm | Select a reference execution engine |
| --json | Emit structured results and diagnostics |
| --profile | Report elapsed time and interpreter steps |
| --steps N, --items N, --text-length N | Set reference-runtime resource limits |
| --emit-c PATH | Emit the supported native C17 subset |
| --native PATH | Compile the supported native subset to a host executable |
| --capsule-root PATH | Opt in to local Capsule snapshots |
| reaper-package validate / lock / verify / pack / install | Validate, lock, distribute and install offline-first source packages |

## Reaper Generative Studios

The repository now contains five Reaper-native generator engines: [Glyphloom, Markforge, Surfacecraft, Diagramica and Kinetica](docs/GENERATIVE_STUDIOS_V1.md). Their `.rpr` sources and contracts are bundled under `reaper.generative`. The coverage ledger maps all 100 source ideas to an explicit maturity state; a module or metadata record is not treated as proof of a complete editor, renderer or media backend.

Run the integrated reference-runtime workbench with:

```sh
python -m reaper applications/generative/workbench.rpr
python -m unittest tests.test_generative_studios -v
```

It runs the configured reference/compatibility checks and native CTest suite. For the language contract, begin with the [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) and run the relevant [conformance corpus](conformance/README.md). A successful test run proves only the tested cases; it does not certify untested backends or privileged effects.

## Reaper Studio and developer UI

Reaper Studio uses the shared [Technical Atlas visual standard](https://github.com/Ivan-VHS/DAK/blob/main/docs/TECHNICAL_ATLAS_VISUAL_SYSTEM_V1.md) as a presentation contract while keeping source editing, diagnostics, execution output and debugger context in their existing editor-first hierarchy. The capture below is the repository's existing Studio screenshot; current live captures are also produced by the dedicated Windows screenshot workflow.


The repository includes a captured view of Reaper Studio. The terminal and toolchain illustrations are supplemental previews; they are not claims that every compiler stage or backend is complete.

![Reaper Studio UI screenshot](assets/screenshots/reaper-studio.png)

![Reaper terminal preview](assets/reaper-terminal-preview.svg)

![Reaper toolchain preview](assets/reaper-toolchain-preview.svg)

## MEMENTO — Living Stickers

MEMENTO is a local-first desktop/mobile PWA for evolving notes. Stickers carry lifecycle state, scheduled return moments, typed relationships, recurrence and a per-card event trail. The Reaper application layer exposes it as `reaper-memento`; the SQLite store uses WAL and full synchronous commits. See [MEMENTO v1](docs/MEMENTO_LIVING_STICKERS_V1.md) for launch instructions, release identity, security and notification boundaries.

## Architecture map

| Concern | Canonical reference |
|---|---|
| Source syntax, types and semantics | [Semantic Core v1](docs/REAPER_SEMANTIC_CORE_V1.md) |
| Supported features and limitations | [Feature matrix](docs/FEATURES.md) |
| Conformance cases and expected behavior | [Conformance corpus](conformance/README.md) |
| Compiler/runtime stage ownership | [Architecture](docs/ARCHITECTURE.md) |
| Reaper-authored CFG compiler and host C17 candidate profile | [Compiler pipeline](docs/COMPILER_PIPELINE_V1.md) · [Release candidate scope](docs/REAPER_COMPILER_RELEASE_CANDIDATE_V1.md) |
| Execution evidence and stage traces | [Execution Trace v1](docs/REAPER_EXECUTION_TRACE_V1.md) |
| Windows developer environment | [Studio / IDE](docs/REAPER_IDE.md) |
| Architectural decisions | [ADRs](docs/adr/README.md) |
| VOLT//15 native runtime/backend | [Backend integration](docs/VOLT15_REAPER_INTEGRATION.md) · [Intrinsic catalogue](docs/SYSTEM_INTRINSICS_BACKEND_V1.md) |
| DuckOS desktop/mobile policy slice (reference runtime + VM; not a native OS) | [Cross-platform policy v1](docs/DUCKOS_CROSS_PLATFORM_RUNTIME_V1.md) · [Reaper source modules](targets/duckos/) |

## Engineering boundaries

## NOO TAH JavaScript runtime

NOO TAH runs JavaScript through the installed Node.js runtime and can use npm/npx when their CLI modules are available. Process actions accept an optional bounded `--timeout SECONDS` (0.1–86400) through the `run`, `check`, `eval`, `repl`, `npm`, `npx`, `install` and `inspect` commands. The default remains unlimited for compatibility with long-running servers and interactive sessions; choose an explicit timeout for bounded scripts and package tasks.

~~~sh
python -m reaper.noo_tah run --timeout 30 scripts/check.mjs
python -m reaper.noo_tah npm --timeout 300 ci
~~~

## Compiler data flow

~~~text
.rpr / .ka source
        |
        v
 lexer -> parser -> AST -> semantic checks
                              |
                 +------------+------------+
                 v                         v
        Python reference runtime    native C17 subset
                 |                         |
                 +------ diagnostics ------+
~~~

## AETHER-2X power policy

The native C17 AETHER module adds a versioned telemetry ABI shared with Pytyliki, validation, deterministic power-profile policy and a capability-gated adapter for hints to the current application only. It does not implement privileged register writes or a hypervisor.

See [AETHER-2X power policy ABI](docs/AETHER_2X_POWER_CONTROL.md).

## Documentation and contribution

- [Reaper 2027 Language Quality Standard](docs/REAPER_2027_LANGUAGE_STANDARD.md) — 300 evidence-tracked qualities and six acceptance gates.

- [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md)
- [Package Manager v1](docs/PACKAGE_MANAGER_V1.md)
- [Feature matrix](docs/FEATURES.md)
- [Compiler pipeline](docs/COMPILER_PIPELINE_V1.md)
- [Multi-level extensions and neurofunction synthesis](docs/MULTI_LEVEL_EXTENSIONS_AND_NEURO_SYNTHESIS_V1.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Compass Navigation System v1](docs/COMPASS_NAVIGATION_SYSTEM_V1.md) — 45 component host model, navigation contracts and bounded C17 bearing primitives.
- [Conformance corpus](conformance/README.md)
- [Q-baka syntax federation](docs/QBAKA_SYNTAX_FEDERATION.md) — compose and install compatible syntax profiles.
- [KA source profile](docs/KA_UKRAINIAN_CODING_PROFILE_V1.md)
- [Reaper UI Runtime v1](docs/REAPER_UI_RUNTIME_V1.md)
- [Studio guide](docs/REAPER_IDE.md)
- [Graphics Minimums v1](docs/GRAPHICS_MINIMUMS_V1.md) — portable Reaper-native visual atoms and scene packets.
- [System Graphics Minimums v1](docs/SYSTEM_GRAPHICS_MINIMUMS_V1.md) — window, row, text-line and button contracts for native system interfaces.
- [Documentation index](docs/README.md)
- [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md)

Preserve syntax, semantic, IR, runtime and backend contracts when changing the language. Reaper is distributed under [Apache-2.0](LICENSE).

## Commercial 66 visual system

This repository uses the shared [COMMERCIAL 66 palette](design-system/COMMERCIAL_66_COLOR_SYSTEM_V1.md) with [machine-readable tokens](design-system/commercial-66.json). Visual balance target: **60% neutral surfaces / 25% structural contrast / 10% primary accent / 5% supporting and status accents**. Reaper identity accent: **Orchid** (`#8E73C4`). Domain data, compiler diagnostics and user media retain their semantic colors.
## New contributor resources

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [Native migration status](docs/REAPER_NATIVE_MIGRATION_INDEX_V1.md) — cross-repository Python-exit gates and verified boundaries.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.

## Ecosystem boundary

See [ECOSYSTEM_BOUNDARIES.md](ECOSYSTEM_BOUNDARIES.md) for this repository's domain ownership, permitted integrations, and cross-project change gates.
