# Reaper — Flow-First Programming Language & Toolchain

![Reaper — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**Нативные приложения:** [Reaper Studio](reaper_desktop.py) · [Kontexa Native Workbench](kontexa/README.md) · [System Control Center](CONTROL_CENTER.md).


[Build and verify](#build-and-verify) · [Product Portfolio Backend](docs/PRODUCT_PORTFOLIO_BACKEND_V1.md) · [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md) · [Language features](docs/FEATURES.md) · [Conformance corpus](conformance/README.md) · [Architecture](docs/ARCHITECTURE.md) · [Studio / IDE](docs/REAPER_IDE.md) · [Documentation index](docs/README.md)

**Visual atlas:** [Identity Profile](docs/visual-atlas/IDENTITY.md) · [Repository Atlas (SVG)](docs/visual-atlas/atlas.svg) · [Tooling Map (SVG)](docs/visual-atlas/TOOLING.svg). · [Studio Tactile Instrument System](docs/REAPER_STUDIO_TACTILE_HYBRID_V1.md)


**A flow-first language, semantic core and multi-surface compiler toolchain.**

Reaper is a programming language for expressing ordered data transformations, typed contracts and explicit effect boundaries. Source files use the .rpr extension. The Ukrainian KA source profile uses .ka files while sharing canonical language semantics.

[Project quality contract](docs/PROJECT_QUALITY_V1.md) · [Language features](docs/FEATURES.md) · [Полная спецификация языка](docs/REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md) · [Stream Processing profile](docs/REAPER_STREAM_PROCESSING_V1.md) (specified proposal) · [Intent Acquisition Framework v1](docs/INTENT_ACQUISITION_FRAMEWORK_V1.md) · [Architecture](docs/ARCHITECTURE.md) · [Studio and IDE](docs/REAPER_IDE.md)

## Reaper Studio — visual preview

```sh
python -m pip install -e .
python -m reaper --check examples/flow.rpr
python -m reaper --help
```

Install and configure optional components separately. A successful source check does not imply that every runtime, native compiler, or external provider is installed.

## Current maturity and boundaries

The project has a working language frontend, diagnostics, CLI, Studio, and safe RPR editing workflows. Compiler/runtime parity, broader conformance, native toolchain maturity, and self-hosting remain separate development targets. Reaper does not claim a dependency-free native compiler or a fully self-hosted bootstrap.

ImageForge runs only when a compatible local backend and model are installed. A plan produced by Hyter or a report produced by .SPIT is reviewable data; neither silently executes project code or rewrites a workspace.

## Explore the project

- [Language overview](LANGUAGE.md)
- [Architecture](ARCHITECTURE.md)
- [Getting started](GETTING_STARTED.md)
- [Visual Help Atlas](VISUAL_HELP_ATLAS.md)
- [NEKO v2 specification](docs/NEKO_V2.md)
- [Hyter and .SPIT specifications](docs/)
- [Releases](https://github.com/Ivan-VHS/Reaper/releases)
- [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md) · [License](LICENSE)


## HopeYouRise deterministic runtime integration

Reaper provides the .rpr policy and validation layer for the HopeYouRise engine. The current integration contains deterministic contracts for world/entity command envelopes, spatial queries, animation graphs, rollback input, asset dependency DAGs, particles, render frame graphs, utility AI, input normalization, independent RNG streams, affine transform hierarchies, navigation, event dispatch, scene-chunk residency and PBR material descriptors.

The mutable simulation world remains owned by the native C17 HYR runtime. Reaper validates deterministic policy and command envelopes; it does not create a second world, poll hardware, submit GPU commands, stream files or mint native combat-hit receipts.

- HYR Reaper runtime architecture: hyr/docs/REAPER_NATIVE_RUNTIME_V3.md
- Canonical runtime policy modules: games/hope_you_rise/runtime/
- 215-line regression pack: tests/hope_you_rise_runtime_v2.rpr

Verify the Reaper source and both execution engines:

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

Use python -m reaper --help for the complete option list. Native FFI loading is opt-in through --allow-native-ffi; load only trusted libraries.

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

## Documentation and contribution

- [Semantic Core](docs/REAPER_SEMANTIC_CORE_V1.md)
- [Feature matrix](docs/FEATURES.md)
- [Compiler pipeline](docs/COMPILER_PIPELINE_V1.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Conformance corpus](conformance/README.md)
- [KA source profile](docs/KA_UKRAINIAN_CODING_PROFILE_V1.md)
- [Studio guide](docs/REAPER_IDE.md)
- [Documentation index](docs/README.md)
- [Unified documentation standard](docs/UNIFIED_DOCUMENTATION_STANDARD.md)
- [Documentation control](docs/DOCUMENTATION_CONTROL.md)
- [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md)

Preserve syntax, semantic, IR, runtime and backend contracts when changing the language. Reaper is distributed under [Apache-2.0](LICENSE).

The [Intent Acquisition Framework v1](docs/INTENT_ACQUISITION_FRAMEWORK_V1.md) documents bounded retrieval, independent stem/steam/stream channels, Cartesian expansion, completeness and effect-free function contracts, with a matching C17 API.

## FAQ

This repository follows the [IVHS Triad 22 color system](design-system/IVHS_COLOR_SYSTEM_V1.md). Validate the canonical 22-color token contract with `python design-system/validate_palette.py`.


## Search terms

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.

## Human Agency

[Human Agency implementation and verification](docs/HUMAN_AGENCY_V1.md)
