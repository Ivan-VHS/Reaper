# Reaper documentation

Reaper is a flow-first systems programming language with a Python reference runtime, Windows Studio and a partial native C17 implementation. This index separates language contracts, tooling boundaries and roadmap material.

## Start here

- [REAPER CONSTITUTION — 666 Rules of Evolution](../CONSTITUTION.md)
- [Ivan-VHS Code Style](IVAN_VHS_CODE_STYLE.md)
- [Psychoporter cognitive-ergonomics profile](https://github.com/Ivan-VHS/DuckOS/blob/main/docs/PSYCHOPORTER_CODE_STYLE.md)
- [Features and maturity](FEATURES.md)
- [Architecture](ARCHITECTURE.md)
- [Hardware language track](HARDWARE_LANGUAGE.md)
- [Declarative file formats and extension registry](FILE_FORMATS_AND_EXTENSIONS_V1.md) — eleven Reaper-owned format specifications, their invariants, dependencies and implementation sequence; the DuckOS-owned .bav bundle remains external.
- [Selfhost migration and repository audit](SELFHOST_AND_REPOSITORY_AUDIT_V1.md) — safe audit requirements, defects in the proposed ring-buffer/self-rewriter samples and staged semantic-preserving migration gates.
- [Implementation roadmap](IMPLEMENTATION_ROADMAP.md)
- [Studio and IDE](REAPER_IDE.md)

## Topic hubs

- [Language, compiler and runtime](clusters/language-toolchain.md)
- [Studio, IDE and user experience](clusters/studio-ide-ui.md)
- [Architecture and system contracts](clusters/architecture-systems.md)
- [Quality, validation and evidence](clusters/quality-evidence.md)
- [Integrations and project federation](clusters/federation-integration.md)
- [Planning, governance and reference material](clusters/planning-governance.md)

## Core technical references

- [Psychoporter 666 coding and human-layer standard](PSYCHOPORTER_666.md)

- [Documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering evolution framework](ENGINEERING_EVOLUTION_FRAMEWORK.md)
- [Repository evolution directives](REPOSITORY_EVOLUTION_DIRECTIVES.md)
- [Defensive security doctrine and BAV context taxonomy](DEFENSIVE_SECURITY_DOCTRINE.md) — read-only repository assurance, context-only labels and the DuckOS .bav bundle boundary.

The Constitution defines direction and review principles. It does not claim that future syntax, native compiler, hardware, package manager or deployment capabilities already exist. Source, tests and CI remain the evidence for implementation status. Treat the Python reference runtime, native compiler track and privileged hardware work as distinct maturity levels.
