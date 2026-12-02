# Reaper documentation

> **Documentation review:** 2026-11-27 UTC · **Reference runtime:** available · **Native C17 track:** partial

[English README](../README.md) · [Українська](../README.uk.md) · [Русский](../README.ru.md) · [简体中文](../README.zh-CN.md) · [Source](https://github.com/Ivan-VHS/Reaper) · [Issues](https://github.com/Ivan-VHS/Reaper/issues)

- [Features and maturity](FEATURES.md)
- [Scenario Flow v1](SCENARIO_FLOW_V1.md) — scenario declarations, scoped numeric registers, inclusive ranges, loop continuation, pipeline mapping and capability boundaries.
- [SEAM Architecture v1](SEAM_ARCHITECTURE_V1.md) — versioned state, root preservation, module contracts, bridge/effect preflight, checkpoints and bounded event folding (reference-runtime only).
- [RFS-01 BlockPulse Architecture](RFS_01_BLOCKPULSE_ARCHITECTURE.md) — bounded spatial nodes/links, pressure-to-axis transitions, source-truth signal filtering, immutable roots and local mesh synchronization.
- [Psychoporter Engineering Code function categories](FUNCTION_CATEGORIES_666.md)
- [Architecture](ARCHITECTURE.md)
- [Reaper System Features v1](REAPER_SYSTEM_FEATURES_V1.md) — ten bounded systems-language contracts and their implementation maturity.
- [System Features ADR](ADR_SYSTEM_FEATURES_V1.md) — native ABI decisions and language integration gates.
- [Snapshot integrity audit capability](SNAPSHOT_INTEGRITY_CAPABILITY.md) — bounded, read-only aggregate snapshot checks and transient no-persist comparison.
- [Snapshot integrity ADR](ADR_SNAPSHOT_INTEGRITY.md) — implementation scope and language-integration boundary.
- [Architecture foundation: 66 concepts](REAPER_ARCHITECTURE_FOUNDATION_66.md) — native C17 registry, nine architectural layers, dependency graph validation and deterministic ordering.
- [Foundational frameworks 1–5](FOUNDATIONAL_FRAMEWORKS_V1.md) — executable Reaper contracts for Framework frame, Platform, Environment, Infrastructure and Architecture.
- [Hardware language track](HARDWARE_LANGUAGE.md)
- [Typed Registry v1](TYPED_REGISTRY.md) — Reaper-native type, layout, platform, ABI, effect and capability contracts.
- [System Runtime ABI v1](SYSTEM_RUNTIME_ABI_V1.md)
- [DABI64 Desktop Host v1](DABI64_DESKTOP_HOST_V1.md)
- [Implementation roadmap](IMPLEMENTATION_ROADMAP.md)
- [50,000-line Reaper-native expansion plan](NATIVE_REAPER_EXPANSION_50000.md)
- [Studio and IDE](REAPER_IDE.md)
- [Mora archive contracts](MORA_ARCHIVE_CONTRACTS.md) — executable `.rpr` validators, record layouts, provenance rules and offline regression fixture.
- [Early mathematics contracts](EARLY_MATH_CONTRACTS.md) — cardinality, one-to-one pairing, lossless partitions, balanced sharing and number composition.
- [NEXUS federation profile](NEXUS_FEDERATION_PROFILE_V1.md) — Reaper ownership, peer contracts and compatibility boundaries.

## Browse by topic

- [Language toolchain](clusters/language-toolchain.md) · [Architecture systems](clusters/architecture-systems.md)
- [Studio IDE and UI](clusters/studio-ide-ui.md) · [Quality evidence](clusters/quality-evidence.md)
- [Federation integration](clusters/federation-integration.md) · [Planning and governance](clusters/planning-governance.md)

## Shared engineering rules

- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering evolution framework](ENGINEERING_EVOLUTION_FRAMEWORK.md)
- [Repository evolution directives](REPOSITORY_EVOLUTION_DIRECTIVES.md)
- [Contribution guide](../CONTRIBUTING.md)
- [Security policy](../SECURITY.md)

## Evidence and maturity

The Python reference runtime is the current behavioral baseline. Canonical IR and the selectable bytecode VM are implemented in that reference track; native C17 is partial and is not feature-equivalent. Runtime quotas are guardrails, not a security sandbox. Hardware descriptions do not automatically grant physical device access.

Describe behavior from source, build configuration, schemas, tests and CI evidence. Mark proposals and roadmap items as planned; do not infer compiler parity from a passing reference-runtime test.

**The index is navigation, not proof of implementation.**
