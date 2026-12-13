# Reaper documentation

## Documentation governance

- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md) — shared terminology, evidence and consolidation policy.
- [Documentation control](DOCUMENTATION_CONTROL.md) — Reaper-specific language, ABI, runtime and publication gates.
- [Compression and integrity](DOCUMENTATION_COMPRESSION_STANDARD.md) — lossless documentation editing.


## Executable implementation

- [Executable LCO and Digital Estate policy v1](EXECUTABLE_LCO_DN_POLICY_V1.md) — native Reaper workflow contracts plus fail-closed Python policy evaluation.


The root [README](../README.md) describes the language, current implementation maturity, build entry point and engineering boundaries. The [Reaper Studio screenshot](../assets/screenshots/reaper-studio.png) shows the editor/workbench UI; terminal and toolchain illustrations remain supplementary previews, not proof of backend completeness.

## Domain workflow profiles

- [Digital Necropolis domain contract v2](DIGITAL_NECROPOLIS_DOMAIN_V2.md) — typed workflows for post-mortem digital estate, consent directives, archive provenance, derived persona manifests, scoped agent capabilities and erasure/revocation.

- [Crystalline Pact Alpha-Genesis domain mapping](LIFE_CONTINUITY_DOMAIN_V1.md#crystalline-pact-alpha-genesis-profile) — typed, read-only SASV workflow IR, concept annotations and governance invariants; central ontology: [Kaskad CP v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/CRYSTALLINE_PACT_ALPHA_GENESIS_V1.md).

- [Life Continuity Observatory domain contract v1](LIFE_CONTINUITY_DOMAIN_V1.md) — read-only typed workflow profile for synchronized climate, thermal, water, sensor and biological research observations; no new language syntax or device-control effects are implied.
- [RVoid — Hymn to the Silicon Void](../domains/rvoid/README.md) — Reaper-native AI assistant architecture, deterministic model routing and the staged Transformer implementation roadmap.

## Language authority

- [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) — normative behavior for the currently supported `.rpr` language slice.
- [Universal language expansion v1](REAPER_UNIVERSAL_LANGUAGE_EXPANSION_V1_RU.md) — target design for a general-purpose `.rpr` language, native systems programming, kernel/firmware, hosted applications, runtime profiles and complete backend gates; specification only.
- [Language grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md) — lexer profile and accepted grammar.
- [KA — Код українською v1](KA_UKRAINIAN_CODING_PROFILE_V1.md) — Ukrainian Reaper syntax profile, `.ka` extension, exact keyword aliases and Unicode identifiers.
- [Features and maturity](FEATURES.md) — implemented, partial, experimental and planned language surfaces.
- [Conformance corpus](../conformance/README.md) — versioned positive/negative cases, expected behavior and stable diagnostics.
- [Semantic Core migration roadmap](REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md) — staged acceptance gates for compiler and runtime work.
- [Spec v1.0](SPEC-REAPER-v1.0.md) and [Plan IR schema](../spec/reaper-plan-ir.v1.schema.json) — versioned language/IR interchange boundary.

The Python tree-walk runtime is a temporary compatibility implementation and differential oracle. It is not the semantic authority. Native C17, typed IR, VM and self-hosting milestones remain independently gated.

## Compiler and runtime

- [Native CLI and application runtime v1](REAPER_NATIVE_CLI_RUNTIME_V1.md) — Reaper-owned compiler/runtime requirements for Python-free native CLI applications and DABI64 host effects.
- [Reaper Game Engine Policy v1](REAPER_GAME_ENGINE_POLICY_V1.md) — pure validation for DAK game-runtime commands, Q16.16 values, bounded batches, world generations and fixed-step admission; native simulation remains DAK-owned.

- [DAK AETHER-PULSE policy profile v1](DAK_AETHER_PULSE_POLICY_PROFILE_V1.md) — DAK-owned pure Reaper policy over bounded local performance aggregates; no new language syntax or ambient system effects.
- [Reaper Game Forge v1](REAPER_GAME_FORGE_V1.md) — 24 game-domain contracts, deterministic dependency validation, bounded tick/profile policies and explicit Pytyliki/platform-host ownership; not a game-engine runtime.
- [Architecture](ARCHITECTURE.md) — ownership and dependency direction.
- [Reaper IR v1](REAPER_IR_V1.md) — current basic-block representation and verifier boundary.
- [Typed compiler IR](NATIVE_IR_EXECUTION.md) — HIR/MIR/LIR contracts and native-emission limits.
- [Execution Trace v1](REAPER_EXECUTION_TRACE_V1.md) — bounded source-mapped evidence stream; backend emission hooks remain incomplete.
- [Reaper System Features](REAPER_SYSTEM_FEATURES_V1.md) — bounded systems-language contracts and maturity.
- [DABI64 Desktop Host](DABI64_DESKTOP_HOST_V1.md) — desktop ABI and host-provider boundary.
- [Native Store Intrinsics v1 RFC](RFC_NATIVE_STORE_V1.md) — proposed `store.*` API, StoreHost ABI, SQLite adapter profile and conformance gates; specification only.
- [Hardware Workspace v1](HARDWARE_WORKSPACE_V1.md) — executable Reaper contracts for target profiles, manifests, memory maps, resource budgets, inspection IR, simulator plans, captured debugging and authorization preflight.

## Developer experience

- [Studio Adaptive Experience v1](STUDIO_ADAPTIVE_EXPERIENCE_V1.md) — 25 executable Reaper policy contracts for contextual UI, spatial behavior, multimodal interaction, privacy, snapshots, eco-rendering and WAL-gated rollback.
- [Studio Dimension Constructors v1](STUDIO_DIMENSION_CONSTRUCTORS_V1.md) — twenty Reaper-native semantic UI constructors with C17 geometry primitives, accessibility, responsive layout and host capability boundaries.
- [Studio Experience Engine 2026](REAPER_STUDIO_EXPERIENCE_ENGINE_2026.md) — shared Studio shell, semantic view model and evidence-governed experience evolution.

- [Studio and IDE](REAPER_IDE.md) — current LSP/DAP transport and supported protocol slice.
- [Examples](../examples/README.md) — runnable and illustrative language examples with implementation boundaries.
- [Applications](../applications/README.md) — application-layer source and build guidance.
- [Frameworks](../frameworks/README.md) — framework catalogue and maturity.
- [Kontexa](../kontexa/README.md) — documentation translation subsystem.
- [PLAGUE](PLAGUE.md) — repository evolution framework and bounded automation policy.

## Verification and governance

- [Conformance suite](../conformance/README.md) — the compatibility gate for every backend claim.
- [Architecture Decision Records](adr/README.md) — accepted changes to ownership and public contracts.
- [Implementation roadmap](IMPLEMENTATION_ROADMAP.md) — staged native compiler/runtime work.
- [Documentation information architecture](INFORMATION_ARCHITECTURE.md) — complete subject map.
- [Contribution guide](../CONTRIBUTING.md) · [Security policy](../SECURITY.md).

## Documentation rule

Use the [documentation compression and integrity standard](DOCUMENTATION_COMPRESSION_STANDARD.md): retain exact language semantics, ABI/IR contracts, diagnostic behavior, platform limits and evidence status; remove duplication only after checking the owning source and conformance corpus.

## Semantic authority and maturity

For the currently supported `.rpr` slice, the normative sources are [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md), `language/semantic_core.v1.json`, the grammar profile and the [versioned conformance corpus](../conformance/README.md). The Python tree-walk runtime is a temporary compatibility implementation and differential oracle, not the language authority. The native C17 AOT path, Typed AST/IR pipeline, self-hosting frontend and editor semantic integration have separate, incomplete acceptance gates. Read the [migration roadmap](REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md) before treating a proposed compiler milestone as delivered.

- [Self-hosted compiler and backend architecture v1](SELF_HOSTED_COMPILER_AND_BACKEND_V1.md) — canonical Typed IR, verified MIR, bytecode/native backends, ABI/object/linking design, Reaper bootstrap and language ownership across the ecosystem.

## Spec and Plan IR conformance

- [Reaper Spec v1.0](SPEC-REAPER-v1.0.md) — language boundary, frozen/experimental scope, target/ABI model and Plan IR contract.
- [Plan IR v1 schema](../spec/reaper-plan-ir.v1.schema.json) — normative machine-readable interchange shape.
- [Plan IR conformance suite](../spec/conformance/plan-ir/index.v1.json) — valid/invalid fixtures, stable diagnostics and deterministic ordering.
- [RFC template](RFC_TEMPLATE.md) — required evidence and compatibility sections for language/IR changes.
- [Changelog](../CHANGELOG.md) — candidate and published release history.

## Key pages
- [NEXUS system-service boundaries](NEXUS_SYSTEM_SERVICE_BOUNDARIES_V1.md) — service ownership and evidence limits.
- [Platform evidence contract](PLATFORM_EVIDENCE_CONTRACT.md) — versioned WHEA/EDAC event envelopes and trust boundaries.
- [NTSR / КНФ-20 scientific corpus review](https://github.com/Ivan-VHS/DAK/blob/main/docs/SCIENTIFIC_CORPUS_REVISION_STANDARD_V1.md) — terminology, formal assumptions, proof/evidence boundaries, conformance reproducibility and semantic compaction for language, IR and ABI claims (dependency: DAK #282).

- [Music Genre Language v1](MUSIC_GENRE_LANGUAGE_V1.md) — native genre descriptor grammar, deterministic blend, semantic distance and implementation boundaries.
- [Semantic domain lexicons v1](SEMANTIC_LEXICONS_V1.md) — five ordered, exact 20-entry metadata columns and Reaper-native validation.
- [Semantic Vocabulary Engine v1](SEMANTIC_VOCABULARY_V1.md) — eight Reaper-native 20-entry English vocabulary profiles with exact lookup and Tree-walk / VM validation.
- [Semantic domain ecosystem v1](SEMANTIC_DOMAIN_ECOSYSTEM_V1.md) — ownership and evidence boundaries across Reaper, DAK, VentuSample, Pytyliki, OPlague and Kaskad.
- [Features and maturity](FEATURES.md)
- [Expressive Precision: Syntax Design Rules v1](EXPRESSIVE_PRECISION_SYNTAX_V1.md) — concise composition, exact aliases, reusable flow, grammar stability and evidence gates for syntax evolution.
- [Computation Models v1](COMPUTATION_MODELS_V1.md) — maps fifteen flow, graph, state, effect, provenance, capability and DSP model families onto canonical Reaper semantics without creating competing syntax.
- [Psychoporter Engineering Code function categories](FUNCTION_ARCHITECTURE_CATEGORIES.md)
- [Architecture](ARCHITECTURE.md)
- [Полная спецификация языка Reaper v1](REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md) — язык от исходного текста до runtime/backend, типы, эффекты, память, IR, безопасность, тестирование и межрепозиторные границы.
- [HARW v1](HARW_V1.md) — Reaper-native JSON-complete typed value and append-only event stream format, framing, CRC32C, schema/dictionary epochs, graph links, indexes, checkpoints and migration gates.
- [Reaper Stream Processing v1](REAPER_STREAM_PROCESSING_V1.md) — proposed `|>`/ `stage`/ `let`/ `->` profile, ten typed stages, symbolic descriptor registry and Lyapunov/projection contracts; not part of Semantic Core v1 yet.
- [Reaper Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) — normative language behavior, implementation authority, Typed AST / IR boundaries and conformance gates.
- [Reaper .rpr Grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md) — exact EBNF and lexer profile for currently accepted source syntax.
- [Repository OS Integration v1](REAPER_REPOSITORY_OS_V1.md) — canonical engineering/package ontology, evidence contracts, KnowledgeIR, PlanIR, lifecycle policy and gated auto-promotion.
- [Reaper IR v1](REAPER_IR_V1.md) — existing Reaper-native basic-block record, CFG verifier invariants and migration limits.
- [GENREFLOW domain v1](GENREFLOW_DOMAIN_V1.md) — genre contracts, ownership across Reaper/VentuSample/Pytyliki/DAK, MIDI boundary and bootstrap maturity.
- [Workframe creation and autoscaling v1](WORKFRAME_AUTOSCALING_V1.md) — 60 versioned frame/workframe kinds, deterministic plan generation and bounded scaling.
- [Hardware language track](HARDWARE_LANGUAGE.md)
- [Processor Engineering Platform v1](PROCESSOR_ENGINEERING_PLATFORM.md) — processor project manifests, Pytyliki host evidence, target/ABI resource admission and the scalar-C17 host AOT workbench boundary.
- [Pytyliki Processor Fabric bridge v1](PYTYLIKI_PROCESSOR_FABRIC_BRIDGE.md) — PPF/evidence import, source-span preservation, typed resource ownership and separate processor backend gates.
