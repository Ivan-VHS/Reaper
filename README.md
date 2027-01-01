# Reaper — Flow-First Programming Language & Toolchain

> A source-first programming language project with a CLI, desktop Studio, diagnostics, safe editing workflows, and versioned integration contracts.

[English (US)](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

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

Requirements depend on the selected workflow. The documented language package uses Python; optional services and integrations have their own prerequisites.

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

## Search terms

Reaper programming language · flow-first language · `.rpr` source editor · programming language diagnostics · Python language tooling · CLI and desktop IDE · deterministic framework planning · NEKO binary container · .NET dependency analysis
