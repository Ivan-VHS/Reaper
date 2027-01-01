<!-- Reaper README · English (US) · project maintainer: Ivan-VHS -->
<div align="center">
<img src="assets/reaper-hero.svg" alt="Reaper language and toolchain hero artwork" width="100%" />
<img src="assets/reaper-architecture.svg" alt="Reaper source-to-runtime architecture diagram" width="49%" />
<img src="assets/screenshots/reaper-studio.png" alt="Reaper Studio desktop screenshot" width="49%" />

# Reaper — Flow-First Programming Language

**One semantic core. Typed FlowIR. Verified lowering. Predictable execution.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Language-.rpr-161616?style=for-the-badge" alt="Reaper .rpr language" />
<img src="https://img.shields.io/badge/Pipeline-typed_FlowIR-f0c94a?style=for-the-badge" alt="Typed FlowIR" />
<img src="https://img.shields.io/badge/Tooling-CLI%20%7C%20Studio-161616?style=for-the-badge" alt="CLI and Studio tooling" />
<img src="https://img.shields.io/badge/README-4_languages-f0c94a?style=for-the-badge" alt="Four languages" />
</div>

## About

Reaper is a flow-first programming language and toolchain for `.rpr` source. Its central design is a staged pipeline from source text through typed intermediate representation and verified lowering to a runtime artifact. The repository also contains language tooling, native components, developer workbenches and explicit integration contracts.

## Core capabilities

- Lexer, parser, syntax profiles and structured runtime for `.rpr` programs.
- Typed FlowIR and a staged source → validation → lowering → artifact pipeline.
- Reaper bytecode execution and semantic models are authored in `.rpr`; the native C17 backend executes a documented, bounded subset.
- Static diagnostics, REPL, JSON output, execution limits and optional hash-chained audit records.
- Modules with explicit imports, isolated scopes, cached exports and dependency-cycle diagnostics.
- Developer surfaces including Clo Reaper Studio, the multi-document RPR File Editor, NEKO tools and SPIT framework utilities.

## Compilation and execution flow

``.rpr source` → lexer / parser → typed FlowIR → validation → verified lowering → VM or target artifact`

## Technology

| Area | Details |
|---|---|
| Language sources | `.rpr` |
| Runtime and tooling | Reaper (.rpr); native C17 backend (bounded) |
| Native components | C17 / CMake |
| Developer surfaces | CLI, REPL, Studio and editor tools |
| Integration model | Versioned contracts and separately configured adapters |

## Quick start

**Start the REPL**

```bash
reaper --version
reaper --repl
```

**Check source without executing it**

```bash
reaper --check path/to/program.rpr
```

**Run a source file**

```bash
reaper path/to/program.rpr
```

Optional native targets:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

## Project map

- [Language runtime and tooling](reaper/)
- [Applications and developer workbenches](applications/)
- [Integrations and adapters](integrations/)
- [Tests and conformance checks](tests/)
- [Native source and build configuration](CMakeLists.txt)

## Engineering boundary

Reaper `.rpr` is the canonical language and semantic source. The native C17 backend currently covers only its verified subset; the broader compatibility host and self-host bootstrap remain transitional work. CMake builds native targets, but the presence of native components does not mean every `.rpr` program is already a standalone native executable. Python-backed compatibility surfaces are not the target production architecture and may be retired only after native parity and Python-absent acceptance gates pass.

## Documentation

- [Language guide](LANGUAGE.md)
- [Getting started](GETTING_STARTED.md)
- [Architecture](ARCHITECTURE.md)
- [Flow-First pipeline contract](PRODUCT_CORE_V1.md)
- [Interactive module atlas](PROJECT_ATLAS.md)
- [SPIT framework](docs/SPIT_V1.md)
- [ImageForge local workflow](docs/IMAGEFORGE_V1.md)

- [Licensing and collaboration](LICENSING_AND_COLLABORATION.md)
- [Release history](https://github.com/Ivan-VHS/Reaper/releases)


The native C17 backend and self-host bootstrap are not yet feature-complete. The broad compatibility host is transitional; no native/self-hosting claim is made until the Python-absent acceptance gates pass.

- [Portfolio-wide Reaper migration — 13 repositories](docs/REAPER_ECOSYSTEM_MIGRATION_V1.md)
- [Unified 13-repository gateway](docs/REAPER_PORTFOLIO_GATEWAY_V1.md)
- [Peer protocol and verified receipts](docs/REAPER_PEER_PROTOCOL_V1.md)
- [Portfolio CLI](docs/REAPER_PORTFOLIO_CLI_V1.md)

## One entry point for the complete repository portfolio

Reaper exposes a single portfolio surface for all 13 Ivan-VHS repositories. Domain implementations remain in their owning projects; Reaper discovers peers, resolves exact capability ownership, validates declared effects and produces bounded invocation plans.

```bash
reaper portfolio list
reaper portfolio show Ivan-VHS/VentuSample
reaper portfolio plan --repository ventusample --operation audio.beat.generate --grant audio.compute --grant filesystem.write
reaper portfolio verify
```

The gateway is intentionally fail-closed. Peer descriptors and adapter contracts currently start as `contract-only`; a plan is not execution. A provider becomes callable only after its native/Reaper binding passes the owning repository's tests and returns a revision-bound receipt accepted by Reaper.

See [Portfolio Gateway v1](docs/REAPER_PORTFOLIO_GATEWAY_V1.md), [Peer Protocol v1](docs/REAPER_PEER_PROTOCOL_V1.md) and [Portfolio CLI v1](docs/REAPER_PORTFOLIO_CLI_V1.md).

## Reaper-first architecture

Reaper (`.rpr`) is the canonical language for this repository's application logic, domain rules, workflow orchestration, validation, tests and developer tools. Native components are retained only for the documented platform, ABI, hardware, rendering, media or real-time boundaries. Python is not an accepted target dependency for shipped runtime or first-party tooling; remaining legacy paths are migration work and must be replaced behavior-first with parity evidence. See [Reaper-first architecture](docs/REAPER_FIRST_ARCHITECTURE_V1.md).

## Maintainer

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [License](LICENSE)
