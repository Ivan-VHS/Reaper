# Reaper documentation

**Documentation baseline:** 2026-11-26 · **Project status:** alpha / multiple implementation tracks.

Start with the [root README](../README.md) for the language/runtime boundary, build commands and current limitations. The [Information Architecture](INFORMATION_ARCHITECTURE.md) page catalogs the complete documentation library.

## Core references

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
- [Architecture](ARCHITECTURE.md)
- [Architecture foundation: 66 concepts](REAPER_ARCHITECTURE_FOUNDATION_66.md) — native C17 registry, nine architectural layers, dependency graph validation and deterministic ordering.
- [Foundational frameworks 1–5](FOUNDATIONAL_FRAMEWORKS_V1.md) — executable Reaper contracts for Framework frame, Platform, Environment, Infrastructure and Architecture.
- [Foundational frameworks 6–10](FOUNDATIONAL_FRAMEWORKS_6_10.md) — Basis, Base, Foundation, Skeleton and Backbone contracts.
- [Hardware language track](HARDWARE_LANGUAGE.md)
- [Canonical IR execution](NATIVE_IR_EXECUTION.md)
- [System Runtime ABI v1](SYSTEM_RUNTIME_ABI_V1.md)
- [Typed Registry v1](TYPED_REGISTRY_V1.md) — allocation-free typed contracts, capability-gated dispatch, schema validation and registry lifecycle.
- [DABI64 Desktop Host v1](DABI64_DESKTOP_HOST_V1.md)
- [Implementation roadmap](IMPLEMENTATION_ROADMAP.md)
- [Framework catalogue](../frameworks/catalog.v1.json) — central index of known Reaper framework families, source entry points, PR states and dependencies.
- [Aesthetic & Architecture Evolution](AESTHETIC_EVOLUTION.md) — typed aesthetic profiles and controlled architecture/design/source evolution.
- [Native typed compiler IR](NATIVE_IR_EXECUTION.md) — shared HIR/MIR/LIR contracts and C17 emission boundaries.
- [Native evolution apply engine](REAPER_AUTONOMOUS_EVOLUTION.md) — signed grant, isolated workspace, topic-branch publication, audit and rollback contract.
- [PLAGUE — Repository Evolution Framework](PLAGUE.md)
- [PLAGUE v1 bounded evolution policy](PLAGUE_FOUNDATION_V1.md)
- [Studio and IDE](REAPER_IDE.md)
- [NEXUS federation profile](NEXUS_FEDERATION_PROFILE_V1.md) — Reaper ownership, peer contracts and compatibility boundaries.

## Browse by topic

- [Language and toolchain](clusters/language-toolchain.md)
- [Studio, IDE and UI](clusters/studio-ide-ui.md)
- [Architecture and system contracts](clusters/architecture-systems.md)
- [Quality and evidence](clusters/quality-evidence.md)
- [Federation and integration](clusters/federation-integration.md)
- [Planning and governance](clusters/planning-governance.md)

## Shared standards

- [Canonical documentation and publication standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Unified engineering standard](UNIFIED_ENGINEERING_STANDARD.md)
- [Engineering evolution framework](ENGINEERING_EVOLUTION_FRAMEWORK.md)
- [Repository evolution directives](REPOSITORY_EVOLUTION_DIRECTIVES.md)
- [Contribution guide](../CONTRIBUTING.md)
- [Security policy](../SECURITY.md)

## Evidence rule

The Python reference runtime, native C17 implementation, hardware adapter contracts and self-hosting frontend are separate maturity levels. Source and tests prove only the paths they exercise. Resource quotas are not a sandbox, an MMIO descriptor is not a physical mapping, and a feature registry is not compiler completeness.
