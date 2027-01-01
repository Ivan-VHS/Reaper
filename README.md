<!-- Reaper README · English (US) · project maintainer: Ivan-VHS -->
<div align="center">
<img src="assets/reaper-hero.svg" alt="Reaper language and toolchain hero artwork" width="100%" />
<img src="assets/reaper-architecture.svg" alt="Reaper source-to-runtime architecture diagram" width="49%" />
<img src="assets/screenshots/reaper-studio.png" alt="Reaper Studio desktop screenshot" width="49%" />

# Reaper — Flow-First Programming Language

**One semantic core. Typed FlowIR. Verified lowering. Reaper-owned execution.**

[English](README.md) · [Українська](README.uk.md) · [Русский](README.ru.md) · [简体中文](README.zh-CN.md)

<img src="https://img.shields.io/badge/Language-.rpr-161616?style=for-the-badge" alt="Reaper .rpr language" />
<img src="https://img.shields.io/badge/Pipeline-typed_FlowIR-f0c94a?style=for-the-badge" alt="Typed FlowIR" />
<img src="https://img.shields.io/badge/Tooling-Reaper%20Only-161616?style=for-the-badge" alt="Reaper-only target architecture" />
</div>

## About

Reaper is a flow-first programming language and toolchain for .rpr source. Its target architecture has one Reaper-authored semantic, compiler and runtime pipeline. CLI, REPL, Studio, LSP, DAP, package tooling, tests, build and release tooling are clients of that shared core—not independent language implementations.

## Core architecture

- Reaper-authored lexer, parser, recovery, source mapping and diagnostics.
- One typed FlowIR pipeline with name/type/effect/ownership analysis, verification and optimization.
- Reaper-owned bytecode, VM, native lowering, object/executable writers, linker and loader.
- Versioned platform ABI contracts with Reaper-authored adapters.
- Reaper-authored developer tools, conformance fixtures, package/build/release orchestration.

Feature maturity is reported per implementation path. A parsed construct is not automatically supported by the VM or native backend; only tested end-to-end behavior is advertised as complete.

## Canonical compilation flow

~~~text
.rpr source
  -> lexer / parser
  -> name, type, effect and ownership analysis
  -> typed FlowIR
  -> verification / optimization
  -> native target lowering
  -> Reaper object / executable writer
  -> Reaper loader and runtime
~~~

## Technology decision

| Area | Canonical implementation |
|---|---|
| Language and semantic core | Reaper (.rpr) |
| Runtime and standard library | Reaper (.rpr) |
| CLI, REPL, Studio, LSP and DAP | Reaper (.rpr) |
| Tests, formatter and package tools | Reaper (.rpr) |
| Build, install and release | Reaper (.rpr) |
| Native code generation | Reaper compiler emitting target binary formats |
| Platform boundary | OS/CPU/device binary and protocol contracts only |

**Python, C/C++, CMake, external assemblers/linkers and other foreign-language runtimes are not permitted as implementation or build dependencies.** Native means code generated and serialized by the Reaper toolchain itself, not a foreign implementation behind a Reaper facade.

## Current migration status

The Reaper-only policy, domain-specific adoption profiles and inventory conformance gate are represented as Reaper source across the 13-repository portfolio. The target architecture is **not yet fully implemented**.

The current Reaper tree still contains C/C++ and CMake sources, the legacy C17 compiler-emission route, GAS emission that expects an external assembler/linker, Python package/workflow metadata and translated .rpr modules containing host-language markers. The public compiler-authority facade now targets verified Reaper IR, but the internal C17 emitter and native runtime still require replacement. The signed Reaper stage-0 bootstrap and deterministic clean-room rebuild are not yet verified.

Migration is evidence-gated: replace implementation and tests first, prove parity and clean-room builds, then retire legacy sources. No foreign implementation is deleted merely because a policy or wrapper exists.

## Portfolio migration

All 13 repositories keep their own domain responsibility while converging on Reaper as their sole implementation language. Foreign implementations are recorded as migration debt, not accepted native exceptions.

- [13-repository Reaper-only migration plan](docs/REAPER_ONLY_PORTFOLIO_MIGRATION_2027.md)
- [Reaper-only architecture](docs/REAPER_FIRST_ARCHITECTURE_V1.md)
- [Detailed compiler/toolchain cutover contract](docs/REAPER_ONLY_MIGRATION_V1.md)
- [Machine-readable Reaper-only portfolio registry](migration/reaper-ecosystem-adoption.v2.json)
- [Machine-readable Reaper cutover manifest](migration/reaper-only-cutover.v1.json)
- [Reaper-authored inventory gate](selfhost/reaper_only_cutover.rpr)
- [Inventory gate conformance tests](selfhost/reaper_only_cutover_tests.rpr)

## Project map

- [Language and compiler modules](reaper/)
- [Self-host compiler and runtime](selfhost/)
- [Standard library](stdlib/)
- [Applications and developer workbenches](applications/)
- [Conformance corpus](conformance/)
- [Documentation](docs/)

## Bootstrap target

The intended clean-room entry is a signed, target-specific Reaper stage-0 executable. Its source commit, compiler version, ABI profile, input digest and provenance must be verified before it is trusted. Stage 1 must build from stage 0 and stage 2 must reproduce stage 1 deterministically. The current repository has not yet passed this end-to-end bootstrap gate.

## Maintainer

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [License](LICENSE)
