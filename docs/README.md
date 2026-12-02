# Reaper documentation

Start with the [project README](../README.md) for installation, first commands and current implementation status.

## Language authority

- [Reaper Language Canon v1](LANGUAGE_CANON.md) — normative syntax, semantics, profiles, compiler boundaries and conformance rules.
- [Language quick reference](../LANGUAGE.md) — concise syntax and examples.
- [Machine-readable language contract](../language/language-canon.v1.json) — versioned contract projection and implementation status.
- [МОСТ language profile](MOST_LANGUAGE_SPEC.md) — exact Russian aliases over canonical Reaper tokens.

The language canon is authoritative for syntax and semantics. Other documents may explain implementation or propose future work, but MUST NOT define competing keywords, operators or runtime meaning.

## Start here

- [Psychoporter 666 coding and human-layer standard](PSYCHOPORTER_666.md)
- [Ivan-VHS Code Style](IVAN_VHS_CODE_STYLE.md)
- [Shared Psychoporter cognitive-ergonomics profile](https://github.com/Ivan-VHS/DuckOS/blob/main/docs/PSYCHOPORTER_CODE_STYLE.md)
- [Features and maturity](FEATURES.md)
- [Reaper framework modules v1](FRAMEWORKS_V1.md)
- [ДОМ Foundation implementation](DOM_FOUNDATION_IMPLEMENTATION.md)
- [Framework portfolio and 50,000-LOC expansion](FRAMEWORK_PORTFOLIO_EXPANSION.md)
- [Machine-readable framework portfolio](../frameworks/portfolio.v1.json)
- [Framework portfolio JSON Schema](../schemas/framework-portfolio.v1.schema.json)
- [Ten-module Reaper smoke program](../examples/frameworks_portfolio_smoke.rpr)
- [Psychoporter 666 function categories](FUNCTION_CATEGORIES_666.md)
- [Architecture](ARCHITECTURE.md)
- [ДОМ — Reaper Fundamental Framework](DOM_FRAMEWORK.md) — canonical runtime architecture, subsystem ownership, public contracts and DAK integration gates.
- [Hardware language track](HARDWARE_LANGUAGE.md)
- [System Runtime ABI v1](SYSTEM_RUNTIME_ABI_V1.md)
- [Typed Registry v1](TYPED_REGISTRY_V1.md) — allocation-free typed contracts, capability-gated dispatch, schema validation and registry lifecycle.
- [DABI64 Desktop Host v1](DABI64_DESKTOP_HOST_V1.md)
- [Framework Core v1](FRAMEWORK_CORE_V1.md)
- [Implementation roadmap](IMPLEMENTATION_ROADMAP.md)
- [Typed structures and target platforms v1](TYPED_STRUCTURES_AND_PLATFORMS_V1.md)
- [Compiler foundations v1](COMPILER_FOUNDATIONS_V1.md) — typed signatures, Result/Option, effects, ownership, IR, packages, and bootstrap gates.
- [Studio and IDE](REAPER_IDE.md)
- [Mora archive contracts](MORA_ARCHIVE_CONTRACTS.md) — executable `.rpr` validators, record layouts, provenance rules and offline regression fixture.
- [NEXUS federation profile](NEXUS_FEDERATION_PROFILE_V1.md) — Reaper ownership, peer contracts and compatibility boundaries.

## Framework discovery

Start with [frameworks/README.md](../frameworks/README.md) for the short module index. The portfolio JSON is the single machine-readable inventory for ДОМ, standalone modules, Federation namespaces, language/runtime subsystems and adjacent integration surfaces. Open and draft PRs remain labelled as such.

## Browse by topic

- [Language and toolchain](clusters/language-toolchain.md)
- [Psychoporter 666 function categories](FUNCTION_CATEGORIES_666.md)
- [Architecture and systems](clusters/architecture-systems.md)
- [Studio and IDE](clusters/studio-ide-ui.md)
- [Quality and evidence](clusters/quality-evidence.md)
- [Federation and integration](clusters/federation-integration.md)
- [Planning and governance](clusters/planning-governance.md)

## Shared standards

- [Product Stage Naming Standard](https://github.com/Ivan-VHS/DuckOS/blob/main/docs/STAGE_NAMING_STANDARD.md) — shared lifecycle labels and migration policy.
- [Reaper Psychoporter — Stage 0.1](REAPER_PSYCHOPORTER_STAGE_0_1.md) — engineering doctrine and coding standard.

- [Psychoporter 666 coding and human-layer standard](PSYCHOPORTER_666.md)
- [Documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering evolution framework](ENGINEERING_EVOLUTION_FRAMEWORK.md)
- [Repository evolution directives](REPOSITORY_EVOLUTION_DIRECTIVES.md)
- [Defensive security doctrine and BAV context taxonomy](DEFENSIVE_SECURITY_DOCTRINE.md) — read-only repository assurance, context-only labels and the DuckOS .bav bundle boundary.

Treat the Python reference runtime, native compiler track, System Runtime host ABI and privileged hardware work as separate maturity levels. Source, tests and CI are the evidence for implemented behavior.
