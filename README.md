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

Reaper is a flow-first programming language and toolchain for .rpr source. Its canonical architecture has one Reaper-authored semantic and compiler pipeline. CLI, REPL, Studio, LSP, DAP, package tooling, tests and release tooling are clients of that shared core—not independent language implementations.

## Core architecture

- Reaper-authored lexer, parser, recovery and source mapping.
- One typed FlowIR pipeline with semantic/effect checks, verification and optimization.
- Reaper-owned bytecode, VM, native lowering, object writers and runtime services.
- Versioned ABI contracts for operating-system boundaries; platform interfaces do not own Reaper language semantics.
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
  -> object / executable writer
  -> Reaper runtime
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
| Host boundary | Explicit operating-system ABI contracts |

**Python, C/C++, CMake and external assemblers are not permitted as final implementation or build dependencies.** Native means code generated and serialized by the Reaper toolchain itself, not a foreign implementation behind a Reaper facade.

## Reaper-only migration status

The target architecture is now encoded in an executable Reaper adoption profile and an inventory gate. The inspected repository baseline still contains 528 C source files, 247 C headers, four additional C++ family files and 23 CMake build definitions. It has no tracked Python source files, but Python metadata, workflow steps and translated .rpr modules with host-language escape markers remain. The repository is therefore **not yet Reaper-only**.

Migration is evidence-gated: replace implementation and tests first, prove parity and clean-room builds, then retire legacy sources. Existing C/C++ and compatibility files are not deleted until working Reaper replacements exist.

- [Reaper-only architecture and adoption profile](docs/REAPER_FIRST_ARCHITECTURE_V1.md)
- [Detailed Reaper-only migration contract](docs/REAPER_ONLY_MIGRATION_V1.md)
- [Machine-readable cutover manifest](migration/reaper-only-cutover.v1.json)
- [Reaper-authored inventory gate](selfhost/reaper_only_cutover.rpr)
- [Inventory gate conformance tests](selfhost/reaper_only_cutover_tests.rpr)

## Project map

- [Language runtime and Reaper modules](reaper/)
- [Self-host compiler and runtime](selfhost/)
- [Standard library](stdlib/)
- [Applications and developer workbenches](applications/)
- [Conformance corpus](conformance/)
- [Documentation](docs/)

## Maintainer

[ Ivan-VHS ](https://github.com/Ivan-VHS) · [License](LICENSE)
