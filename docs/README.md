# Reaper documentation

> **Editorial revision · 2026-11-28:** Documentation navigation and editorial presentation refreshed; existing authorship, licenses and upstream notices remain unchanged.
> **Shared editorial profile:** [Psychoporter 666 Documentation Style v1.1](https://github.com/Ivan-VHS/DAK/blob/main/docs/PSYCHOPORTER_DOCUMENTATION_STYLE_V1.md) — presentation is shared; each repository's technical contracts and product identity remain distinct.


Start with the [project README](../README.md) for installation, first commands and current implementation status. The [documentation map](INFORMATION_ARCHITECTURE.md) links every topic area.

[English README](../README.md) · [Українська](../README.uk.md) · [Русский](../README.ru.md) · [简体中文](../README.zh-CN.md) · [Source](https://github.com/Ivan-VHS/Reaper) · [Issues](https://github.com/Ivan-VHS/Reaper/issues)

- [Features and maturity](FEATURES.md)
- [МОСТ / LITHOS::FLOW](MOST_LITHOS_FLOW_PROFILE.md) — усиленный русский словарь, точные псевдонимы, предметная лексика и границы исполняемого профиля.
- [Psychoporter Engineering Code function categories](FUNCTION_CATEGORIES_666.md)
- [Architecture](ARCHITECTURE.md)
- [Reaper System Features v1](REAPER_SYSTEM_FEATURES_V1.md) — ten bounded systems-language contracts and their implementation maturity.
- [System Features ADR](ADR_SYSTEM_FEATURES_V1.md) — native ABI decisions and language integration gates.
- [Snapshot integrity audit capability](SNAPSHOT_INTEGRITY_CAPABILITY.md) — bounded, read-only aggregate snapshot checks and transient no-persist comparison.
- [Snapshot integrity ADR](ADR_SNAPSHOT_INTEGRITY.md) — implementation scope and language-integration boundary.
- [Architecture foundation: 66 concepts](REAPER_ARCHITECTURE_FOUNDATION_66.md) — native C17 registry, nine architectural layers, dependency graph validation and deterministic ordering.
- [Foundational frameworks 1–5](FOUNDATIONAL_FRAMEWORKS_V1.md) — executable Reaper contracts for Framework frame, Platform, Environment, Infrastructure and Architecture.
- [Pytyliki Hardware IR v1](PYTYLIKI_HARDWARE_IR_V1.md) — strict producer/consumer interchange, typed metadata preservation, pure CanonicalIR lowering and effect isolation.
- [Hardware language track](HARDWARE_LANGUAGE.md)
- [Processor Engineering Platform v1](PROCESSOR_ENGINEERING_PLATFORM.md) — processor project manifests, Pytyliki host evidence, target/ABI resource admission and the scalar-C17 host AOT workbench boundary.
- [Pytyliki Processor Fabric bridge v1](PYTYLIKI_PROCESSOR_FABRIC_BRIDGE.md) — PPF/evidence import, source-span preservation, typed resource ownership and separate processor backend gates.
- [Processor Fabric typed IR v1](PROCESSOR_FABRIC_TYPED_IR.md) — Reaper-owned type/effect/ownership binding and verified SemanticGraph sidecar; distinct from stack VM bytecode.
- [Processor backend prototypes v1](PROCESSOR_BACKENDS_V1.md) — independent RV32I assembler/linker/emulator, combinational RTL and bounded formal-equivalence prototypes with explicit qualification boundaries.
- [Processor Fabric typed IR v1](PROCESSOR_FABRIC_TYPED_IR.md) — Reaper-owned type/effect/ownership binding and verified SemanticGraph sidecar; distinct from stack VM bytecode.
- [Typed Registry v1](TYPED_REGISTRY.md) — Reaper-native type, layout, platform, ABI, effect and capability contracts.
- [Neural Systems Contract v1](NEURAL_SYSTEMS_CONTRACT_V1.md) — bounded dense neural inference/training, deterministic contracts and the twenty-profile architecture catalog.
- [System Runtime ABI v1](SYSTEM_RUNTIME_ABI_V1.md)
- [DABI64 Desktop Host v1](DABI64_DESKTOP_HOST_V1.md)
- [Implementation roadmap](IMPLEMENTATION_ROADMAP.md)
- [50,000-line Reaper-native expansion plan](NATIVE_REAPER_EXPANSION_50000.md)
- [Studio and IDE](REAPER_IDE.md)
- [Mora archive contracts](MORA_ARCHIVE_CONTRACTS.md) — executable `.rpr` validators, record layouts, provenance rules and offline regression fixture.
- [Early mathematics contracts](EARLY_MATH_CONTRACTS.md) — cardinality, one-to-one pairing, lossless partitions, balanced sharing and number composition.
- [Mathematical research contracts v1](MATHEMATICAL_RESEARCH_CONTRACTS_V1.md) — 51 typed contracts across 17 open-problem domains, mapped to bounded Pytyliki C11 kernels.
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

- [System Functions v1](SYSTEM_FUNCTIONS.md) — bounded runtime APIs, guarantees and implementation limits.

## Related mathematical research

- [Vyunenko Theory K3 v0.4.0 — external research reference](VYUNENKO_K3_RESEARCH_REFERENCE.md) — a mathematical note on the radix-1000 completion; no Reaper runtime or ABI dependency.
