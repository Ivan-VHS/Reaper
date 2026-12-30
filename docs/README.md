# Reaper documentation

- [HopeYouRise Audio Engine v1](../hyr/docs/AUDIO_ENGINE_V1.md) — bounded C17 game music/SFX mixer, realtime DSP, sample-rate/bit-depth profiles and verification boundary.
- [HYR Audio Integration v1](HYR_AUDIO_INTEGRATION_V1.md) — Reaper policy, DAK host bridge and device-provider ownership.

## Portfolio and cross-repository documentation

- [Ivan-VHS project portfolio](IVAN_VHS_PORTFOLIO_INDEX.md) — one canonical map of all ten connected repositories, build/test entry points and cross-project ownership boundaries.
- [Nested README catalog](IVAN_VHS_README_CATALOG.md) — navigation to all 315 component, integration, example and subproject README files across the portfolio.

## GitHub automation and engineering assistants

- [GitHub Auto-Mentor & Forge v3.1](github_mentor_forge.rpr) — declarative Reaper policy for repository bootstrap, repair, CI/CD, review, issues, API safety, untrusted-content handling and release readiness. It requires a separate permission-scoped host adapter and does not execute GitHub operations itself.
- [Code Mentor v2](../CodeMentor_v2.rpr) — general Reaper-native engineering reference module; the Forge profile adds the specialized GitHub repository-automation policy.

## Documentation governance

- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md) — shared terminology, evidence and consolidation policy.
- [Documentation control](DOCUMENTATION_CONTROL.md) — Reaper-specific language, ABI, runtime and publication gates.
- [Compression and integrity](DOCUMENTATION_COMPRESSION_STANDARD.md) — lossless documentation editing.


## Executable implementation

- [Reaper Repository Rule Engine v1](REAPER_REPO_RULE_ENGINE_V1.md) — deterministic Reaper-native repository rules/planning plus a bounded C17 GitHub host-request preflight.
- [Executable LCO and Digital Estate policy v1](EXECUTABLE_LCO_DN_POLICY_V1.md) — native Reaper workflow contracts plus fail-closed Python policy evaluation.


The root [README](../README.md) describes the language, current implementation maturity, build entry point and engineering boundaries. Architecture, terminal and toolchain illustrations are supplementary explanations, not proof of backend completeness.

## Creative capabilities

- [Creative Capability Federation v1](CREATIVE_CAPABILITY_FEDERATION_V1.md) — evidence-based capability registry and provider admission for advanced UI/graphics, game runtime, VentuSample audio, cross-repository integration and bounded self-improvement.

## Domain workflow profiles

- [Digital Necropolis domain contract v2](DIGITAL_NECROPOLIS_DOMAIN_V2.md) — typed workflows for post-mortem digital estate, consent directives, archive provenance, derived persona manifests, scoped agent capabilities and erasure/revocation.

- [Crystalline Pact Alpha-Genesis domain mapping](LIFE_CONTINUITY_DOMAIN_V1.md#crystalline-pact-alpha-genesis-profile) — typed, read-only SASV workflow IR, concept annotations and governance invariants; central ontology: [Kaskad CP v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/CRYSTALLINE_PACT_ALPHA_GENESIS_V1.md).

- [Life Continuity Observatory domain contract v1](LIFE_CONTINUITY_DOMAIN_V1.md) — read-only typed workflow profile for synchronized climate, thermal, water, sensor and biological research observations; no new language syntax or device-control effects are implied.
- [RVoid — Hymn to the Silicon Void](../domains/rvoid/README.md) — Reaper-native AI assistant architecture, deterministic model routing and the staged Transformer implementation roadmap.

## Language authority

- [Native Stream Processing frontend v1](REAPER_STREAM_PROCESSING_NATIVE_V1.md) — opt-in C17 structural parser and `.neka.rpr` manifest validation; execution and IR lowering remain gated.
- [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) — normative behavior for the currently supported `.rpr` language slice.
- [Reaper Project Loom v1](REAPER_PROJECT_LOOM_V1.md) — unified read-only project map of `.rpr` imports, static analysis, package lock integrity and delivery evidence.
- [Universal language expansion v1](REAPER_UNIVERSAL_LANGUAGE_EXPANSION_V1_RU.md) — target design for a general-purpose `.rpr` language, native systems programming, kernel/firmware, hosted applications, runtime profiles and complete backend gates; specification only.
- [Language grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md) — lexer profile and accepted grammar.
- [Frontend 2027 integration map](REAPER_FRONTEND_2027_INTEGRATION.md) — canonical ownership across C17, Python and self-hosted frontends; operator collisions, golden tests, recovery boundaries and evidence gates.
- [KA — Код українською v1](KA_UKRAINIAN_CODING_PROFILE_V1.md) — Ukrainian Reaper syntax profile, `.ka` extension, exact keyword aliases and Unicode identifiers.
- [Features and maturity](FEATURES.md) — implemented, partial, experimental and planned language surfaces.
- [300-component language surface](LANGUAGE_SURFACE_300_V1.md) — complete inventory with stable IDs, implementation evidence and next gates.
- [Conformance corpus](../conformance/README.md) — versioned positive/negative cases, expected behavior and stable diagnostics.
- [Semantic Core migration roadmap](REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md) — staged acceptance gates for compiler and runtime work.
- [Spec v1.0](SPEC-REAPER-v1.0.md) and [Plan IR schema](../spec/reaper-plan-ir.v1.schema.json) — versioned language/IR interchange boundary.

The Python tree-walk runtime is a temporary compatibility implementation and differential oracle. It is not the semantic authority. Native C17, typed IR, VM and self-hosting milestones remain independently gated.

## Project workflows

- [Reaper Project Hub v1](REAPER_PROJECT_HUB_V1.md) — единый офлайн-обзор .rpr-модулей, import-графа, статической проверки, package manifest и lock integrity.

## Compiler and runtime

- [Neural Frameworks v1](NEURAL_FRAMEWORKS_V1.md) — in-process offline CPU learning engine, model catalogue, training API and current backend boundaries.
- [Neural AutoTeacher v1](NEURAL_AUTO_TEACHER_V1.md) — automatic local training plans, validation, evaluation and checkpoints across the full eight-model stack.

- [Software GPU fallback v1](SOFTWARE_GPU_FALLBACK_V1.md) — Reaper-side bounded backend selection and request admission for the Pytyliki CPU fallback.
- [Reaper Vision C# runtime integration v1](reaper-vision-csharp-integration-v1.md) — .NET 10 desktop media player, NativeAOT adapter for the existing Polyglot C17 ABI, explicit host admission and current implementation maturity.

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

- [Game Engine & HopeYouRise Portfolio v1](GAME_ENGINE_AND_HYR_PORTFOLIO_V1.md) — consolidated ownership, HYR C17 maturity, Reaper policies, DAK host boundaries, Potreby adapter and 0–100 roadmap.
- [Unified Capability Federation v1](REAPER_CAPABILITY_FEDERATION_V1.md) — evidence-governed maturity map for visual, game, audio, interoperability and self-improvement capabilities.

## Developer experience

- [Reaper Project Atlas v1](REAPER_PROJECT_ATLAS_V1.md) — unified repository architecture spine and evidence-backed `.rpr` module/dependency map.

- [Studio Adaptive Experience v1](STUDIO_ADAPTIVE_EXPERIENCE_V1.md) — 25 executable Reaper policy contracts for contextual UI, spatial behavior, multimodal interaction, privacy, snapshots, eco-rendering and WAL-gated rollback.
- [Studio Dimension Constructors v1](STUDIO_DIMENSION_CONSTRUCTORS_V1.md) — twenty Reaper-native semantic UI constructors with C17 geometry primitives, accessibility, responsive layout and host capability boundaries.
- [Studio Experience Engine 2026](REAPER_STUDIO_EXPERIENCE_ENGINE_2026.md) — shared Studio shell, semantic view model and evidence-governed experience evolution.
- [Reaper Loom v1](REAPER_LOOM_V1.md) — a self-contained offline project atlas built from the canonical `.rpr` import graph and static evidence.

- [Studio and IDE](REAPER_IDE.md) — current LSP/DAP transport and supported protocol slice.
- [Reaper Loom v1 — Workspace Atlas](REAPER_LOOM_V1.md) — Reaper-native workspace registry, bounded .rpr dependency graph, deterministic dependency order and offline HTML dashboard.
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
- [Reaper Stream Processing v1](REAPER_STREAM_PROCESSING_V1.md) — proposed `|>`/`stage`/`let`/`->` profile, ten typed stages, symbolic descriptor registry and Lyapunov/projection contracts; not part of Semantic Core v1 yet.
- [Reaper Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) — normative language behavior, implementation authority, Typed AST / IR boundaries and conformance gates.
- [Reaper .rpr Grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md) — exact EBNF and lexer profile for currently accepted source syntax.
- [Repository OS Integration v1](REAPER_REPOSITORY_OS_V1.md) — canonical engineering/package ontology, evidence contracts, KnowledgeIR, PlanIR, lifecycle policy and gated auto-promotion.
- [Reaper IR v1](REAPER_IR_V1.md) — existing Reaper-native basic-block record, CFG verifier invariants and migration limits.
- [GENREFLOW domain v1](GENREFLOW_DOMAIN_V1.md) — genre contracts, ownership across Reaper/VentuSample/Pytyliki/DAK, MIDI boundary and bootstrap maturity.
- [Conformance corpus](../conformance/README.md) — versioned golden and differential seed suite.
- [Semantic Core migration roadmap](REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md) — evidence-based status for the fifteen workstreams and staged acceptance gates.
- [Early Mathematics Semantics v1](EARLY_MATHEMATICS_SEMANTICS_V1.md) — exact quantity, counting, part–whole, rational, measurement, geometry, pattern and time semantics; specified only.
- [Reaper System Features v1](REAPER_SYSTEM_FEATURES_V1.md) — ten bounded systems-language contracts and their implementation maturity.
- [System Features ADR](ADR_SYSTEM_FEATURES_V1.md) — native ABI decisions and language integration gates.
- [Snapshot integrity audit capability](SNAPSHOT_INTEGRITY_CAPABILITY.md) — bounded, read-only aggregate snapshot checks and transient no-persist comparison.
- [Snapshot integrity ADR](ADR_SNAPSHOT_INTEGRITY.md) — implementation scope and language-integration boundary.
- [Architecture foundation: 66 concepts](REAPER_ARCHITECTURE_FOUNDATION_66.md) — native C17 registry, nine architectural layers, dependency graph validation and deterministic ordering.
- [Dependency-First Flow v1](DEPENDENCY_FIRST_FLOW_V1.md) — Reaper's flow-first source contract, typed dependency identities, deterministic planning and provenance explanations.
- [Semantic Hypergraph and Source Map](SEMANTIC_HYPERGRAPH_AND_SOURCE_MAP.md) — typed graph sidecar, content addressing, validation and implementation boundaries.
- [Foundational frameworks 1–5](FOUNDATIONAL_FRAMEWORKS_V1.md) — executable Reaper contracts for Framework frame, Platform, Environment, Infrastructure and Architecture.
- [Hyter v1](HYTER_V1.md) — Reaper-native framework unification, semantic pruning, reproducible workframe.lock, wfplan.bin and deterministic snapshots/rollback.
- [Workframe creation and autoscaling v1](WORKFRAME_AUTOSCALING_V1.md) — 60 versioned frame/workframe kinds, deterministic plan generation and bounded scaling.
- [Hardware language track](HARDWARE_LANGUAGE.md)
- [Processor Engineering Platform v1](PROCESSOR_ENGINEERING_PLATFORM.md) — processor project manifests, Pytyliki host evidence, target/ABI resource admission and the scalar-C17 host AOT workbench boundary.
- [Pytyliki Processor Fabric bridge v1](PYTYLIKI_PROCESSOR_FABRIC_BRIDGE.md) — PPF/evidence import, source-span preservation, typed resource ownership and separate processor backend gates.
- [Processor Fabric typed IR v1](PROCESSOR_FABRIC_TYPED_IR.md) — Reaper-owned type/effect/ownership binding and verified SemanticGraph sidecar; distinct from stack VM bytecode.
- [Processor backend prototypes v1](PROCESSOR_BACKENDS_V1.md) — independent RV32I assembler/linker/emulator, combinational RTL and bounded formal-equivalence prototypes with explicit qualification boundaries.
- [Processor Fabric typed IR v1](PROCESSOR_FABRIC_TYPED_IR.md) — Reaper-owned type/effect/ownership binding and verified SemanticGraph sidecar; distinct from stack VM bytecode.
- [Typed Registry v1](TYPED_REGISTRY.md) — Reaper-native type, layout, platform, ABI, effect and capability contracts.
- [Neural Systems Contract v1](NEURAL_SYSTEMS_CONTRACT_V1.md) — bounded dense neural inference/training, deterministic contracts and the twenty-profile architecture catalog.
- [RVoid Transformer Architecture v1](../domains/rvoid/docs/TRANSFORMER_ARCHITECTURE_V1.md) — decoder-only Transformer model descriptor, GQA/RMSNorm/RoPE/SwiGLU shape constraints, parameter estimation and artifact-binding boundary.
- [System Runtime ABI v1](SYSTEM_RUNTIME_ABI_V1.md)
- [DABI64 Desktop Host v1](DABI64_DESKTOP_HOST_V1.md)
- [Implementation roadmap](IMPLEMENTATION_ROADMAP.md)
- [Framework catalogue](../frameworks/catalog.v1.json) — central index of known Reaper framework families, source entry points, PR states and dependencies.
- [Aesthetic & Architecture Evolution](AESTHETIC_EVOLUTION.md) — typed aesthetic profiles and controlled architecture/design/source evolution.
- [Native typed compiler IR](NATIVE_IR_EXECUTION.md) — shared HIR/MIR/LIR contracts and C17 emission boundaries.
- [Programming Code Engine v1](PROGRAMMING_CODE_ENGINE_V1.md) — shared 20-capability code lifecycle registry, ownership and backend maturity boundaries.
- [Native evolution apply engine](REAPER_AUTONOMOUS_EVOLUTION.md) — signed grant, isolated workspace, topic-branch publication, audit and rollback contract.
- [PLAGUE — Repository Evolution Framework](PLAGUE.md)
- [PLAGUE v1 bounded evolution policy](PLAGUE_FOUNDATION_V1.md)
- [Studio and IDE](REAPER_IDE.md)
- [Mora archive contracts](MORA_ARCHIVE_CONTRACTS.md) — executable `.rpr` validators, record layouts, provenance rules and offline regression fixture.
- [Early mathematics contracts](EARLY_MATH_CONTRACTS.md) — cardinality, one-to-one pairing, lossless partitions, balanced sharing and number composition.
- [Mathematical research contracts v1](MATHEMATICAL_RESEARCH_CONTRACTS_V1.md) — 51 typed contracts across 17 open-problem domains, mapped to bounded Pytyliki C11 kernels.
- [AXIOM Computational Runtime v1](AXIOM_COMPUTATIONAL_RUNTIME_V1.md) — Reaper-native probabilistic-value records, covariance-aware moment propagation, intervals, constraints, Pareto filtering and precision decisions.
- [NEXUS federation profile](NEXUS_FEDERATION_PROFILE_V1.md) — Reaper ownership, peer contracts and compatibility boundaries.
- [Reaper Backend Federation v1](REAPER_BACKEND_FEDERATION_V1.md) — canonical typed backend envelope, six repository bindings, capability/effect ownership, resource budgets and local-first execution rules.

## DAK platform contracts

- [DAK desktop and boot policy contracts v1](DAK_DESKTOP_BOOT_CONTRACTS_V1.md) — proposed Reaper contract groups for native desktop sessions, display surfaces, portals, boot adapters, trust evidence and recovery. This is a specification; source modules and runtime enforcement are not yet delivered.
- [DAK native desktop and DAK Boot architecture v1](https://github.com/Ivan-VHS/DAK/blob/main/docs/DESKTOP_AND_DAKBOOT_ARCHITECTURE_V1.md) — canonical OS-owned architecture and implementation gates.

## Browse by topic

- [Language and toolchain](clusters/language-toolchain.md)
- [Native build cache v1](NATIVE_BUILD_CACHE_V1.md) — content-addressed cache for the existing native C17 single-source backend.
- [Psychoporter Engineering Code function categories](FUNCTION_ARCHITECTURE_CATEGORIES.md)
- [Architecture and systems](clusters/architecture-systems.md)
- [Studio and IDE](clusters/studio-ide-ui.md)
- [Quality and evidence](clusters/quality-evidence.md)
- [Federation and integration](clusters/federation-integration.md)
- [Planning and governance](clusters/planning-governance.md)

## Shared engineering rules

- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering evolution framework](ENGINEERING_EVOLUTION_FRAMEWORK.md)
- [Repository evolution directives](REPOSITORY_EVOLUTION_DIRECTIVES.md)
- [Contribution guide](../CONTRIBUTING.md)
- [Security policy](../SECURITY.md)

## Evidence and maturity

The Python reference runtime is the current behavioral baseline. Canonical IR and the selectable bytecode VM are implemented in that reference track; native C17 is partial and is not feature-equivalent. Runtime quotas are guardrails, not a security sandbox. Hardware descriptions do not automatically grant physical device access.

- [Engine Foundry v1](ENGINE_FOUNDRY_V1.md) — twenty Reaper-native engine entry points, bounded registry, lifecycle and cooperative dispatch.
- [System Functions v1](SYSTEM_FUNCTIONS.md) — bounded runtime APIs, guarantees and implementation limits.

## Repository structure

- [Repository structure profile](REPOSITORY_STRUCTURE_PROFILE.md) — maps the shared standard to Reaper language sources, runtime/compiler, native interfaces, registries and tests.

## Human continuity research

- [HC-CRG policy core v1](HC_CRG_POLICY_V1.md) — voluntary participation, evidence maturity, lifecycle review gates and explicit separation from biological device operation.

- [Resource Handles, File I/O and SQLite Runtime v1](RESOURCE_HANDLE_IO_SQLITE_IR_RUNTIME_V1.md) — versioned HIR/MIR resource types, ownership, Path, block I/O, SQLite, transaction cleanup and C17 bootstrap contract.


## Game runtime

- [HYR Engine v1](HYR_ENGINE_V1.md) — standalone C17 runtime, fixed-step simulation, deterministic state hash and ownership boundaries.
- [HopeYouRise / Reaper integration v1](HOPE_YOU_RISE_REAPER_INTEGRATION_V1.md) — combat, sprite-presentation, game-audio and platform responsibility map.
- [HopeYouRise Game Audio Integration v1](HOPE_YOU_RISE_AUDIO_V1.md) — cue policy, stream/mix flow and host/device ownership.
- [HYR Game Audio Runtime v1](../hyr/AUDIO_ENGINE_V1.md) — callback, SPSC, voice, bus, profile and qualification contract.

- [HYR ecosystem adapters v1](HYR_ECOSYSTEM_ADAPTERS_V1.md) — integration boundaries for Duck, Pytyliki, OPlague, Kaskad, MEMENTO, Ynifed, VentuSample and SAM.


## Documentation quality profile

- [Repository documentation profile](DOCUMENTATION_PROFILE_V1.md) — this project's minimum context, technical details, evidence and useful-visual rules for independently readable pages.
- [Shared documentation standard v1.3](https://github.com/Ivan-VHS/DAK/blob/docs/standalone-visual-documentation-v1/docs/UNIFIED_DOCUMENTATION_STANDARD.md) — common document roles, self-containment, technical preservation and visual-information acceptance.
