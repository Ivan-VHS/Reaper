# Reaper documentation

- [Reaper DAK System Language Profile v1](DAK_SYSTEM_LANGUAGE_PROFILE_V1.md) — dimensional types, address spaces, capabilities, effects, bounded profiles, determinism and typed IR requirements.

Start with the [project README](../README.md) for installation, first commands and current implementation status. The [documentation map](INFORMATION_ARCHITECTURE.md) links every topic area.

- [Language + Studio productization v1](REAPER_LANGUAGE_STUDIO_PRODUCTIZATION_V1_RU.md) — Reaper-specific architecture for the canonical frontend, verified compiler pipeline, LSP/DAP, native Studio, ecosystem boundaries and one-pass verification.

- [Architectural restructuring program v1](ARCHITECTURAL_RESTRUCTURING_PROGRAM_V1.md) — repository-specific module boundaries, dependency direction, migration gates and acceptance criteria.

- [Source decomposition v1](SOURCE_DECOMPOSITION_V1.md) — five native source compilation modules, preserved core target and next static-library extraction gates.

## Semantic authority and maturity

For the currently supported `.rpr` slice, the normative sources are [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md), `language/semantic_core.v1.json`, the grammar profile and the [versioned conformance corpus](../conformance/README.md). The Python tree-walk runtime is a temporary compatibility implementation and differential oracle, not the language authority. The native C17 AOT path, Typed AST/IR pipeline, self-hosting frontend and editor semantic integration have separate, incomplete acceptance gates. Read the [migration roadmap](REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md) before treating a proposed compiler milestone as delivered.

## Key pages
- [NEXUS system-service boundaries](NEXUS_SYSTEM_SERVICE_BOUNDARIES_V1.md) — service ownership and evidence limits.
- [Platform evidence contract](PLATFORM_EVIDENCE_CONTRACT.md) — versioned WHEA/EDAC event envelopes and trust boundaries.

- [Music Genre Language v1](MUSIC_GENRE_LANGUAGE_V1.md) — native genre descriptor grammar, deterministic blend, semantic distance and implementation boundaries.
- [Features and maturity](FEATURES.md)
- [Expressive Precision: Syntax Design Rules v1](EXPRESSIVE_PRECISION_SYNTAX_V1.md) — concise composition, exact aliases, reusable flow, grammar stability and evidence gates for syntax evolution.
- [Programming Mechanisms Vocabulary v1](PROGRAMMING_MECHANISMS_V1.md) — exact metadata labels for the software/code-authoring concept; not executable syntax.
- [XENOLITH Flow Contract v1](XENOLITH_FLOW_CONTRACT_V1.md) — typed flow plans, explicit ownership/effects and the Reaper-to-Pytyliki validation boundary.
- [Psychoporter Engineering Code function categories](FUNCTION_ARCHITECTURE_CATEGORIES.md)
- [Architecture](ARCHITECTURE.md)
- [Полная спецификация языка Reaper v1](REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md) — язык от исходного текста до runtime/backend, типы, эффекты, память, IR, безопасность, тестирование и межрепозиторные границы.
- [Reaper Stream Processing v1](REAPER_STREAM_PROCESSING_V1.md) — proposed `|>`/`stage`/`let`/`->` profile, ten typed stages, symbolic descriptor registry and Lyapunov/projection contracts; not part of Semantic Core v1 yet.
- [Reaper Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) — normative language behavior, implementation authority, Typed AST / IR boundaries and conformance gates.
- [Reaper .rpr Grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md) — exact EBNF and lexer profile for currently accepted source syntax.
- [Reaper IR v1](REAPER_IR_V1.md) — existing Reaper-native basic-block record, CFG verifier invariants and migration limits.
- [Compiler pipeline v1](COMPILER_PIPELINE_V1.md) — executable Reaper-authored source-to-Typed-AST/MIR/CFG pipeline slice, optimization passes and backend boundaries.
- [Dependency-First Flow v1](DEPENDENCY_FIRST_FLOW_V1.md) — graph-analysis architecture subordinate to Semantic Core, with deterministic dependency planning and provenance.
- [Semantic Hypergraph and Source Map](SEMANTIC_HYPERGRAPH_AND_SOURCE_MAP.md) — typed graph sidecar, identity, validation and implementation limits.
- [Conformance corpus](../conformance/README.md) — versioned golden and differential seed suite.
- [Semantic Core migration roadmap](REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md) — evidence-based status for the fifteen workstreams and staged acceptance gates.
- [Early Mathematics Semantics v1](EARLY_MATHEMATICS_SEMANTICS_V1.md) — exact quantity, counting, part–whole, rational, measurement, geometry, pattern and time semantics; specified only.
- [Reaper Backend Foundations v1](REAPER_BACKEND_FOUNDATIONS_V1.md) — executable backend registry for memory lifetimes, SIMD, interrupt/DMA/MMIO, DABI64, replay, formatting, dispatch, panic policy and capabilities.\n- [Reaper System Features v1](REAPER_SYSTEM_FEATURES_V1.md) — ten bounded systems-language contracts and their implementation maturity.
- [System Features ADR](ADR_SYSTEM_FEATURES_V1.md) — native ABI decisions and language integration gates.
- [Snapshot integrity audit capability](SNAPSHOT_INTEGRITY_CAPABILITY.md) — bounded, read-only aggregate snapshot checks and transient no-persist comparison.
- [Snapshot integrity ADR](ADR_SNAPSHOT_INTEGRITY.md) — implementation scope and language-integration boundary.
- [Architecture foundation: 66 concepts](REAPER_ARCHITECTURE_FOUNDATION_66.md) — native C17 registry, nine architectural layers, dependency graph validation and deterministic ordering.
- [Foundational frameworks 1–5](FOUNDATIONAL_FRAMEWORKS_V1.md) — executable Reaper contracts for Framework frame, Platform, Environment, Infrastructure and Architecture.
- [Governance domain frameworks v1](GOVERNANCE_FRAMEWORKS_V1.md) — nineteen Reaper domain-framework contracts integrated into the unified catalog.
- [Workframe creation and autoscaling v1](WORKFRAME_AUTOSCALING_V1.md) — 60 versioned frame/workframe kinds, deterministic plan generation and bounded scaling.
- [Hardware language track](HARDWARE_LANGUAGE.md)
- [GodRa language specification](GODRA_LANGUAGE_SPEC.md) — shared Reaper ↔ Pytyliki mathematical source language.
- [GodRa interoperability contract](GODRA_INTEROP.md) — portable GDX/1 source-exchange envelope, platform rules and adapter boundary.
- [GodRa machine contract](GODRA_CONTRACT_V1.json) — synchronized language, exchange, implementation and proof-policy versions.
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

- [VHS Ecosystem 2035 — Reaper profile](VHS_ECOSYSTEM_2035_PROFILE.md) — Reaper ownership of language semantics, IR/VM, policy, evidence adapters and cross-repository boundaries.
- [Reaper + Pytyliki migration target](REAPER_PYTYLIKI_ONLY_TARGET.md) — canonical language ownership, bootstrap status and retirement gates.

## Browse by topic

- [Language and toolchain](clusters/language-toolchain.md)
- [Psychoporter Engineering Code function categories](FUNCTION_ARCHITECTURE_CATEGORIES.md)
- [Architecture and systems](clusters/architecture-systems.md)
- [Studio and IDE](clusters/studio-ide-ui.md)
- [Quality and evidence](clusters/quality-evidence.md)
- [Federation and integration](clusters/federation-integration.md)
- [Planning and governance](clusters/planning-governance.md)

## Shared rules

- [Psychoporter Engineering Code coding and human-layer standard](PSYCHOPORTER_ENGINEERING_CODE.md)
- [Documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering evolution framework](ENGINEERING_EVOLUTION_FRAMEWORK.md)
- [Repository evolution directives](REPOSITORY_EVOLUTION_DIRECTIVES.md)

Treat the Python reference runtime, native compiler track, System Runtime host ABI and privileged hardware work as separate maturity levels. Source, tests and CI are the evidence for implemented behavior.

- [OPlague GPU telemetry v1 ingestion](OPLAGE_GPU_TELEMETRY.md)

- [System Functions v1](SYSTEM_FUNCTIONS.md) — bounded runtime APIs, guarantees and implementation limits.

## Repository structure

- [Repository structure profile](REPOSITORY_STRUCTURE_PROFILE.md) — maps the shared standard to Reaper language sources, runtime/compiler, native interfaces, registries and tests.

- [Five development directions — Reaper adaptation](FIVE_DIRECTIONS_ADAPTED.md) — evidence-based ownership, priorities and acceptance gates for driver contracts, processor targets, the language, OS integration and DSP orchestration.
