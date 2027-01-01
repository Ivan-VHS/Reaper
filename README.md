<!-- Reaper README · English · top-tier repository identity v1 -->
<div align="center">
<img src="assets/reaper-hero.svg" alt="Reaper language and toolchain hero artwork" width="100%" />
<img src="assets/reaper-architecture.svg" alt="Reaper source-to-runtime architecture diagram" width="49%" />
<img src="assets/screenshots/reaper-studio.png" alt="Reaper Studio desktop screenshot" width="49%" />

# Reaper — Flow-First Programming Language

**One semantic core. Typed FlowIR. Verified lowering. Predictable execution.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Language-.rpr-171717?style=for-the-badge" alt="Reaper .rpr language" />
<img src="https://img.shields.io/badge/IR-Typed%20FlowIR-d4af37?style=for-the-badge" alt="Typed FlowIR" />
<img src="https://img.shields.io/badge/Tools-CLI%20%7C%20Studio-171717?style=for-the-badge" alt="CLI and Studio" />
</div>

## Overview

Reaper is a flow-first programming language and toolchain for `.rpr` source. Its pipeline moves source text through parsing, typed intermediate representation, validation and verified lowering toward a runtime or target artifact. The repository also contains language tooling, developer workbenches, integration adapters and conformance contracts.

## Core capabilities

- Lexer, parser, syntax profiles and structured runtime for `.rpr` programs.
- Typed FlowIR and a staged source → validation → lowering → artifact pipeline.
- Reaper bytecode execution and semantic models authored in `.rpr`; the native C17 backend executes a documented bounded subset.
- Static diagnostics, REPL, JSON output, execution limits and optional hash-chained audit records.
- Modules with explicit imports, isolated scopes, cached exports and dependency-cycle diagnostics.
- CLI, Clo Reaper Studio, multi-document RPR File Editor, NEKO tools and SPIT framework utilities.

## Compilation and execution model

```text
`.rpr` source → lexer and parser → typed FlowIR → validation → verified lowering → VM or target artifact.
```

## Quick start

Use the Reaper CLI/runtime for `.rpr` workflows. Native backend targets require CMake and a C17-capable compiler. Optional desktop and integration tools have their own host requirements.

Start the REPL and inspect source without executing it:

```bash
reaper --version
reaper --repl
reaper --check path/to/program.rpr
reaper path/to/program.rpr
```

## Native backend

Optional native targets:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Engineering boundaries

The native C17 backend currently supports only its documented verified subset. The broader compatibility host and self-host bootstrap remain transitional; a native or self-hosting claim requires Python-absent acceptance gates and parity evidence. Building native targets with CMake does not make every `.rpr` program a standalone native executable.

## Architecture ownership

Reaper `.rpr` is the canonical source for language semantics, application policy, workflows, validation, tests and first-party developer tools. Native components remain for qualified platform, ABI, hardware, rendering, media or real-time boundaries.

## Documentation

- [Language guide](LANGUAGE.md)
- [Getting started](GETTING_STARTED.md)
- [Architecture](ARCHITECTURE.md)
- [Flow-First pipeline contract](PRODUCT_CORE_V1.md)
- [Interactive module atlas](PROJECT_ATLAS.md)
- [SPIT framework](docs/SPIT_V1.md)
- [ImageForge local workflow](docs/IMAGEFORGE_V1.md)
- [Portfolio Reaper migration](docs/REAPER_ECOSYSTEM_MIGRATION_V1.md)
- [Licensing and collaboration](LICENSING_AND_COLLABORATION.md)
- [Release history](https://github.com/Ivan-VHS/Reaper/releases)

## Verification

Run source checks with `reaper --check`. Native targets use CMake where enabled; conformance expectations are defined by project contracts and tests.

## Contributing and license

Contributions should follow [CONTRIBUTING.md](CONTRIBUTING.md). Licensing terms are in [LICENSING_AND_COLLABORATION.md](LICENSING_AND_COLLABORATION.md).

---

<sub>Maintained by [Ivan-VHS](https://github.com/Ivan-VHS). Status claims are limited to the verified implementation boundaries described above.</sub>
