# Reaper

> **Product system:** [PRODUCT_SYSTEM.md](PRODUCT_SYSTEM.md)
> **Competitive readiness:** [COMPETITIVE_READINESS.md](COMPETITIVE_READINESS.md) · [Ecosystem program](docs/ECOSYSTEM_COMPETITIVE_READINESS.md)

**Главный центр приложения:** [Control Center](control-center/) · [Карта системы](CONTROL_CENTER.md).


![Reaper — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** This repository is part of an evidence-led engineering portfolio. The shared parent layer unifies contrast, typography and a restrained gold signal; Reaper's language identity, technical scope and maturity remain authoritative. [Portfolio brand standard](docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).

![Ivan-VHS](assets/ivan-vhs-brand.svg)

**A flow-first language, semantic core and multi-surface compiler toolchain.**

**Make execution explicit. Give every effect a contract. Verify semantics before trusting a backend.**

Reaper is a systems programming language with its own UTF-8 source format (.rpr), semantic specification, diagnostics and developer tools. Programs are modelled as typed flows: data movement, state transitions, invariants and effects are intended to be visible and checkable rather than hidden inside host-language conventions.

## Desktop build and release

[**Reaper Studio Windows x64 build workflow**](.github/workflows/desktop-build.yml) · [GitHub Releases](https://github.com/Ivan-VHS/Reaper/releases)


## Reaper Retro — native classic-game workbench

Reaper Retro adds a native C17 emulation core and a dedicated Tkinter workbench to Reaper Studio. The first executable guest profile is **CHIP-8** (64×32 display, 16-key keypad, bounded instruction execution and CPU/register inspection). Open the **Игры / Retro** menu or run `reaper-retro` to launch the workbench.

The platform catalog also reserves explicit profiles for Game Boy/Color, NES, SNES, Sega Master System and Mega Drive, Atari 2600, Game Boy Advance and arcade boards. Those cores remain **planned**, not falsely advertised as runnable. MS-DOS/early PC is an external-host profile. No game ROMs or commercial BIOS files are bundled; the first native loader accepts user-provided `.ch8` and `.c8` images only.

Build the native core with the normal CMake build. It is isolated behind the versioned `reaper-retro-c/v1` ABI and does not change Reaper language semantics.

## Desktop application


## REAPER 456 // NEUROFABRIC

**456 is Reaper's cognitive execution standard** for registering, composing and governing neurofunctions and automations. Its four execution phases, five orchestration roles and six runtime guarantees are implemented in the reference runtime.

- [456 NeuroFabric v1 — architecture, contracts and API](docs/REAPER_456_NEUROFABRIC_V1.md)
- [Runnable `.rpr` pipeline](examples/neuro456_pipeline.rpr)
- Source API: `stdlib/neuro456.rpr`

The reference implementation provides deterministic event routing, dependency ordering, payload schemas, host-controlled effect capabilities, transactional state patches and bounded run tracing. It is an orchestration substrate, not a neural-network inference engine. Native C17 and VM-independent ABI parity are not yet claimed.

## VHS Polyglot Studio

**One local-first IDE shell for the Ivan-VHS project fleet.** Polyglot Studio unifies source editing, project navigation, native build/test/run tasks, local toolchain discovery and Git operations across the ten configured repositories. Each repository keeps its native language semantics, compilers, dependency graph and release contract.

Install the Reaper package and launch the unified IDE with:

~~~sh
python -m pip install -e .
reaper-polyglot-studio
~~~

See [VHS Polyglot Studio v1](docs/POLYGLOT_STUDIO_V1.md) for the repository federation and task contract, plus [Polyglot Studio Engines v1](docs/POLYGLOT_STUDIO_ENGINES_V1.md) for real LSP/DAP transports, diagnostics, dependency indexing, task engines, launch configuration and the current capability boundaries.

## Reaper2 — ecosystem launcher

Reaper2 is the desktop catalog and per-user installer for the Reaper ecosystem. It lets users connect Reaper Studio and individual bundled utilities, and install pinned source checkouts for Pytyliki, OPlague and VentuSample.

Run the launcher after installing the package:

~~~sh
reaper2
~~~

The command-line interface is also available:

~~~sh
reaper2 list
reaper2 install reaper-studio tool-game-tuner
reaper2 install pytyliki oplage ventusample
reaper2 verify
reaper2 update
~~~

Bundled tools are activated in the user's Reaper2 registry without copying their existing program files. External projects are checked out at fixed Git commits; the current ecosystem previews do not provide binary release assets, so source installation must not be confused with a ready-to-run desktop build. See [the Reaper2 implementation and trust boundary](docs/REAPER2_LAUNCHER_V1.md).

## Language model

- **Flow composition:** the :: operator composes transformations in an explicit order.
- **Contracts:** supported constructs express preconditions, postconditions and state invariants.
- **Effects:** I/O, state changes and privileged operations have explicit boundaries.
- **Diagnostics:** stable diagnostic codes and source locations serve CLI and editor workflows.
- **Implosive optimization:** the native C17 value-IR optimizer offers verified live-value compaction; see [Implosion Integration v1](docs/IMPLOSION_INTEGRATION_V1.md).
- **Execution:** the Python reference runtime is the behavioral reference for the supported language slice.
- **KA profile:** Ukrainian keywords and Unicode identifiers map to the same canonical semantics.

The project is actively evolving. The distinctions below matter when choosing Reaper for a task.

~~~rpr
craft double(value) {
    yield value * 2
}

make values := [1, 2, 3, 4, 5]
make doubled := values :: map(double)
emit doubled
~~~

A construct not implemented by a particular backend must not be assumed to work merely because it parses in another tool.

## Modern Style System

Reaper includes named, semantics-preserving source presentation profiles: neo-modern, minimal, compact, expressive and classic. They control whitespace density and indentation without creating dialects or changing program behavior.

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
| Typed IR v2 contracts | Additive native effect/capability and ownership/region verifier over Typed IR v1 | Partial; no source producer, move/borrow data-flow proof or v2 backend consumer yet |
| VOLT//15 backend | Intrinsic-gated native subset | Not a general-purpose native backend |

The Python tree-walk runtime is retained as a temporary compatibility implementation and differential reference. It is not the normative definition of Reaper and should not be mistaken for the final production runtime. Native implementations must establish compatibility with tests rather than inherit it by assertion.

## Requirements and installation

Run the repository verification entry point from the project root:

## HopeYouRise deterministic runtime integration

This runs the configured reference/compatibility checks and native CTest suite. To understand what a passing result covers, use the [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md), [feature matrix](docs/FEATURES.md) and [conformance corpus](conformance/README.md) together. Tests prove only the cases they execute.

## Studio and interface identity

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

Use python -m reaper --help for the complete option list. Native FFI loading is opt-in through --allow-native-ffi; load only trusted libraries.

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
- [Language Experience Profile](docs/REAPER_LANGUAGE_EXPERIENCE_PROFILE_V1_RU.md) — the unified quality bar for simplicity, learnability, expressiveness, flow, and evidence-based maturity.
- [P0–P4 Language Platform](docs/REAPER_COMPILER_CONTRACTS_V2_RU.md) — unified types, diagnostics, Typed AST/IR, developer experience, Hollow, streams, macros and self-hosting roadmap.
- [Getting started (Russian)](docs/REAPER_GETTING_STARTED_RU.md) — first runnable .rpr programs.
- [Feature matrix](docs/FEATURES.md)
- [Compiler pipeline](docs/COMPILER_PIPELINE_V1.md)
- [Multi-level extensions and neurofunction synthesis](docs/MULTI_LEVEL_EXTENSIONS_AND_NEURO_SYNTHESIS_V1.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Compass Navigation System v1](docs/COMPASS_NAVIGATION_SYSTEM_V1.md) — 45 component host model, navigation contracts and bounded C17 bearing primitives.
- [Conformance corpus](conformance/README.md)
- [Q-baka syntax federation](docs/QBAKA_SYNTAX_FEDERATION.md) — compose and install compatible syntax profiles.
- [KA source profile](docs/KA_UKRAINIAN_CODING_PROFILE_V1.md)
- [Studio guide](docs/REAPER_IDE.md)
- [Graphics Minimums v1](docs/GRAPHICS_MINIMUMS_V1.md) — portable Reaper-native visual atoms and scene packets.
- [System Graphics Minimums v1](docs/SYSTEM_GRAPHICS_MINIMUMS_V1.md) — window, row, text-line and button contracts for native system interfaces.
- [Documentation index](docs/README.md)
- [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md)

Preserve syntax, semantic, IR, runtime and backend contracts when changing the language. Reaper is distributed under [Apache-2.0](LICENSE).

## Internal frontend migration

The target architecture and current compatibility surfaces are tracked in [Internal Frontend Migration v1](docs/INTERNAL_FRONTEND_MIGRATION_V1.md) and `.vhs/frontend-migration.v1.json`. Reaper is the intended source language for UI semantics; Pytyliki owns the future bounded native renderer. The current browser and Tk surfaces remain compatibility implementations until the typed UI IR, renderer and behavioural parity gates are complete.

## Shared visual system

This repository follows the [IVHS Triad 22 color system](design-system/IVHS_COLOR_SYSTEM_V1.md). Validate the canonical 22-color token contract with `python design-system/validate_palette.py`.

## Governance: approvals, amounts and language choice

## QI Mastery — Reaper technical discipline system

The QI Mastery framework models demonstrated Reaper fluency as an evidence-gated score, a bounded work reserve and a technical skill atlas. The atlas currently contains 22 discipline families and 483 unique skill identifiers spanning compiler stages, native targets, memory, kernels, concurrency, data structures, networking, web runtimes, cloud/edge, infrastructure, CI/CD, observability and delivery.

- [QI Mastery v1](docs/QI_MASTERY_SYSTEM_V1.md)
- [QI Mastery Technical Atlas v1](docs/QI_MASTERY_TECHNICAL_ATLAS_V1.md)
- [Reaper-native module](frameworks/qi_mastery.rpr)
- [Technical skill atlas](frameworks/qi_mastery/atlas.rpr)
- [Runnable atlas example](examples/qi_mastery_atlas_demo.rpr)

Run the atlas checks from the repository root:
~~~sh
python -m reaper --check frameworks/qi_mastery.rpr
python -m reaper --check frameworks/qi_mastery/atlas.rpr
python -m reaper tests/qi_mastery_smoke.rpr
python -m reaper tests/qi_mastery_atlas_smoke.rpr
~~~

The catalogue expresses learning and capability contracts; it does not claim every listed native, kernel, network or cloud backend is already implemented.

## New contributor resources

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [Native migration status](docs/REAPER_NATIVE_MIGRATION_INDEX_V1.md) — cross-repository Python-exit gates and verified boundaries.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.

## Ecosystem boundary

See [ECOSYSTEM_BOUNDARIES.md](ECOSYSTEM_BOUNDARIES.md) for this repository's domain ownership, permitted integrations, and cross-project change gates.
