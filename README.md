# Reaper — Flow-First Programming Language & Toolchain

![Reaper — Ivan-VHS portfolio hero](docs/uiux/hero.svg)

**IVAN-VHS / IMPERIAL NOIR & GLASS.** This repository is part of an evidence-led engineering portfolio. The shared parent layer unifies contrast, typography and a restrained gold signal; the product's own identity, technical scope and maturity remain authoritative. [Portfolio brand standard](docs/IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md).

Reaper is a language and toolchain for expressing program intent in structured `.rpr` source. Its editor, frontend, runtime, command-line tools, and integrations are separate stages of one contract-driven system. The current project emphasizes readable workflows, explicit boundaries, and diagnostics that retain useful context.

## Language and toolchain capabilities

- **Language frontend:** parse and inspect Reaper source, with typed structures and stable `RPR-E####` diagnostics where defined.
- **CLI and Studio:** run documented source checks and work with the language through the command-line interface and desktop environment.
- **RPR File Editor:** edit multiple `.rpr` documents with syntax highlighting, canonical diagnostics, safe saves, and formatting. Opening or saving a file does not execute it.
- **NEKO v2:** pack, verify, inspect, and unpack a lossless indexed container through Reaper APIs and the `reaper-neko` CLI.
- **Hyter:** compile bounded framework descriptors into deterministic, digest-bound plans with explicit promotion and rollback snapshots. It does not perform universal cross-language source fusion.
- **.SPIT:** inspect .NET workspaces, trace project dependencies, identify NuGet version drift, and produce deterministic evolution plans through the documented C# 14 / .NET 10 tool.
- **ImageForge:** optional, separately installed local image-generation service. Model weights and compatible inference backends are not bundled.

## Quick start


![Reaper — Flow Foundry](docs/uiux/hero.svg)

**Visual atlas:** [Identity Profile](docs/visual-atlas/IDENTITY.md) · [Repository Atlas (SVG)](docs/visual-atlas/atlas.svg) · [Tooling Map (SVG)](docs/visual-atlas/TOOLING.svg). · [Studio Tactile Instrument System](docs/REAPER_STUDIO_TACTILE_HYBRID_V1.md)


**A flow-first language, semantic core and multi-surface compiler toolchain.**

Reaper is a programming language for expressing ordered data transformations, typed contracts and explicit effect boundaries. Source files use the .rpr extension. The Ukrainian KA source profile uses .ka files while sharing canonical language semantics.

[![CI](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/ci.yml)
[![Desktop build](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/desktop-build.yml)
[![CodeQL](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/Ivan-VHS/Reaper/actions/workflows/codeql.yml)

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

The standalone HYR export remains C17 + Zig and excludes Python artifacts. Python is used above only to launch Reaper's existing language toolchain in its own repository CI.


## Search terms

- [Getting started](GETTING_STARTED.md) — build, run, and verify the first supported workflow.
- [FAQ](FAQ.md) — answers to common beginner questions and project boundaries.

## Human Agency

[Human Agency implementation and verification](docs/HUMAN_AGENCY_V1.md)
