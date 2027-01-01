- [Product naming standard](PRODUCT_NAMING_STANDARD.md) — canonical product spellings, capitalization and compatibility rules.
- [Product naming audit — 2026-12](PRODUCT_NAMING_AUDIT_2026-12.md) — reviewed portfolio identities, corrections, exceptions and verification scope.

# Reaper documentation

## GitHub automation and engineering assistants

- [GitHub Auto-Mentor & Forge v3.1](github_mentor_forge.rpr) — declarative Reaper policy for repository bootstrap, repair, CI/CD, review, issues, API safety, untrusted-content handling and release readiness. It requires a separate permission-scoped host adapter and does not execute GitHub operations itself.
- [Code Mentor v2](../CodeMentor_v2.rpr) — general Reaper-native engineering reference module; the Forge profile adds the specialized GitHub repository-automation policy.

## Documentation governance

- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md) — shared terminology, evidence and consolidation policy.
- [Documentation control](DOCUMENTATION_CONTROL.md) — Reaper-specific language, ABI, runtime and publication gates.
- [Compression and integrity](DOCUMENTATION_COMPRESSION_STANDARD.md) — lossless documentation editing.


Start with the [project README](../README.md) for current implementation status. The [Reaper-only self-hosting decision](REAPER_ONLY_SELF_HOSTING_V1_RU.md) is the latest authority for the runtime/toolchain migration. The [documentation map](INFORMATION_ARCHITECTURE.md) links every topic area.

- [Reaper-only self-hosting v1](REAPER_ONLY_SELF_HOSTING_V1_RU.md) — Python-free bootstrap, compiler/VM ownership, Reaper-authored toolchain, retirement gates and current migration evidence.
- [Language + Studio productization v1](REAPER_LANGUAGE_STUDIO_PRODUCTIZATION_V1_RU.md) — Reaper-specific architecture for the canonical frontend, verified compiler pipeline, LSP/DAP, native Studio, ecosystem boundaries and one-pass verification.


- [Executable LCO and Digital Estate policy v1](EXECUTABLE_LCO_DN_POLICY_V1.md) — native Reaper workflow contracts plus fail-closed Python policy evaluation.

The root [README](../README.md) describes the language, current implementation maturity, build entry point and engineering boundaries. The [Reaper Studio screenshot](../assets/screenshots/reaper-studio.png) shows the editor/workbench UI; terminal and toolchain illustrations remain supplementary previews, not proof of backend completeness.

- [Five line concepts expansion v1](LINE_CONCEPTS_EXPANSION_V1_RU.md) — separate failure policy, structured errors, Hollow concept state, explicit scene navigation and checked calculation pipeline modules.

- [30-example concept gallery](CONCEPT_GALLERY_30_V1_RU.md) — 30 standalone executable examples expanding Failure, Error, Hollow, Scene and Calculation flows.

## Domain workflow profiles

- [Akira World IR v1](AKIRA_WORLD_IR_V1_RU.md) — Reaper-domain policy, C17 JSON loader/verifier, stable-ID lookup API, CLI validator and continuity-aware Story IR for the manga and film.

- [Digital Necropolis domain contract v2](DIGITAL_NECROPOLIS_DOMAIN_V2.md) — typed workflows for post-mortem digital estate, consent directives, archive provenance, derived persona manifests, scoped agent capabilities and erasure/revocation.

- [Crystalline Pact Alpha-Genesis domain mapping](LIFE_CONTINUITY_DOMAIN_V1.md#crystalline-pact-alpha-genesis-profile) — typed, read-only SASV workflow IR, concept annotations and governance invariants; central ontology: [Kaskad CP v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/CRYSTALLINE_PACT_ALPHA_GENESIS_V1.md).

- [Life Continuity Observatory domain contract v1](LIFE_CONTINUITY_DOMAIN_V1.md) — read-only typed workflow profile for synchronized climate, thermal, water, sensor and biological research observations; no new language syntax or device-control effects are implied.
- [RVoid — Hymn to the Silicon Void](../domains/rvoid/README.md) — Reaper-native AI assistant architecture, deterministic model routing and the staged Transformer implementation roadmap.
- [AI Primitives v1](AI_PRIMITIVES_V1.md) — bounded Reaper-native numerical, activation, tensor, attention, learning, vision, retrieval and evaluation functions.

## Reaper developer workbench

- [Developer-workbench reconciliation](REAPER_R7_R14_RECONCILIATION_V1.md) — current diagnostic, source-coordinate, LSP, DAP, native compiler and conformance stages.
- [Machine-readable source adoption map](../ecosystem/legacy-work-adoption.v1.json) — internal source provenance, current owner and maturity only.

## Language authority

- [REPO-LANG-SYMBIOSIS v1](REPO_LANGUAGE_SYMBIOSIS_V1.md) — ten-repository portfolio contracts, staged language extension and explicit integration graph.

- [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) — normative behavior for the currently supported `.rpr` language slice.
- [Единые compiler contracts v2](REAPER_COMPILER_CONTRACTS_V2_RU.md) — Type Model, Diagnostic v2, UTF-8 SourceMap, Typed AST v2 и Canonical IR v2.
- [P1 Developer Experience](REAPER_P1_DEVELOPER_EXPERIENCE_V1_RU.md) — formatter, IntelliSense, semantic editor services и учебная траектория.
- [Первые 30 минут с Reaper](REAPER_GETTING_STARTED_RU.md) — короткий исполняемый маршрут для новичка.
- [P2 Types, Hollow, Result/Option, matching, generics и DSL](REAPER_P2_TYPES_PATTERNS_DSL_V1_RU.md) — языковые типы и честная карта зрелости.
- [P3 Streaming, async и concurrency](REAPER_P3_STREAM_ASYNC_CONCURRENCY_V1_RU.md) — bounded streams, backpressure, task scopes и scheduler.
- [P4 Macros, incremental build и self-hosting](REAPER_P4_MACROS_INCREMENTAL_SELFHOST_V1_RU.md) — hygiene, cache invalidation и bootstrap gates.
- [Machine-readable language contracts](../spec/language/README.md) — JSON Schemas для P0–P4.
- [Reaper Language Experience Profile v1](REAPER_LANGUAGE_EXPERIENCE_PROFILE_V1_RU.md) — единый инженерный стандарт восьми качеств языка: простота, обучаемость, выразительность, потоковость, свобода синтаксиса и доказуемая зрелость.
- [Universal language expansion v1](REAPER_UNIVERSAL_LANGUAGE_EXPANSION_V1_RU.md) — target design for a general-purpose `.rpr` language, native systems programming, kernel/firmware, hosted applications, runtime profiles and complete backend gates; specification only.
- [Platform integration architecture v1](REAPER_PLATFORM_INTEGRATION_V1_RU.md) — 24-domain capability matrix for OS APIs, drivers, ABI/object formats, GPU, GUI, multimedia, security, packaging and provider maturity.
- [Language grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md) — lexer profile and accepted grammar.
- [Reaper Polyflow v1](REAPER_POLYFLOW_V1.md) — typed branching, convergence, non-causal crossings and feedback; current source-level graph module and maturity boundaries.
- [KA — Код українською v1](KA_UKRAINIAN_CODING_PROFILE_V1.md) — Ukrainian Reaper syntax profile, `.ka` extension, exact keyword aliases and Unicode identifiers.
- [Foreign-source file migration v1](FOREIGN_SOURCE_FILE_MIGRATION_V1.md) — repository routing, preserved interfaces and evidence gates for moving executable behavior into internal languages.
- [Features and maturity](FEATURES.md) — implemented, partial, experimental and planned language surfaces.
- [AFFECT expressive-state extension v1](AFFECTIVE_STATE_EXTENSION_V1.md) — versioned affective-state records, bounded modifiers, regulation, transitions, explicit stimulus response and derived tone/expression metadata.
- [Conformance corpus](../conformance/README.md) — versioned positive/negative cases, expected behavior and stable diagnostics.
- [Semantic Core migration roadmap](REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md) — staged acceptance gates for compiler and runtime work.
- [Spec v1.0](SPEC-REAPER-v1.0.md) and [Plan IR schema](../spec/reaper-plan-ir.v1.schema.json) — versioned language/IR interchange boundary.

The Python tree-walk runtime is a temporary compatibility implementation and differential oracle. It is not the semantic authority. Native C17, typed IR, VM and self-hosting milestones remain independently gated.

## QI Mastery and technical disciplines

- [QI Mastery v1](QI_MASTERY_SYSTEM_V1.md) — evidence-gated Reaper fluency score, seven mastery domains, reserve deduction/recovery and capability thresholds.
- [QI Mastery Technical Atlas v1](QI_MASTERY_TECHNICAL_ATLAS_V1.md) — 22 Reaper-native discipline families and 483 unique skills spanning compiler, native, system, network, web, cloud and delivery engineering.

## Compiler and runtime

- [Reaper Game Engine Policy v1](REAPER_GAME_ENGINE_POLICY_V1.md) — pure validation for DAK game-runtime commands, Q16.16 values, bounded batches, world generations and fixed-step admission; native simulation remains DAK-owned.
- [HopeYouRise Sprite and Animation Presentation v1](HOPE_YOU_RISE_PRESENTATION_V1.md) — bounded C17 ARGB8888 atlas renderer, nearest-neighbour pixel sampling, deterministic frame clips/events and explicit GPU/provider boundaries.

- [DAK AETHER-PULSE policy profile v1](DAK_AETHER_PULSE_POLICY_PROFILE_V1.md) — DAK-owned pure Reaper policy over bounded local performance aggregates; no new language syntax or ambient system effects.
- [Reaper Game Forge v1](REAPER_GAME_FORGE_V1.md) — 24 game-domain contracts, deterministic dependency validation, bounded tick/profile policies and explicit Pytyliki/platform-host ownership; not a game-engine runtime.
- [Compass Navigation System v1](COMPASS_NAVIGATION_SYSTEM_V1.md) — 45 component models, bearing/tilt correction, map scales, Reaper source contracts and a bounded C17 geometry API; sensor acquisition remains host-owned.
- [Architecture](ARCHITECTURE.md) — ownership and dependency direction.
- [Runtime execution model](RUNTIME_PLATFORM.md) — backend ownership, Interpreter bootstrap, session cleanup, quotas and native maturity boundaries.
- [Reaper IR v1](REAPER_IR_V1.md) — current basic-block representation and verifier boundary.
- [Typed compiler IR](NATIVE_IR_EXECUTION.md) — HIR/MIR/LIR contracts and native-emission limits.
- [Typed IR v2 overlay](../schemas/reaper.typed-ir.v2.schema.json) — additive effect, capability, ownership and region contract over Typed IR v1.
- [Multi-language capability registry](../language/multilanguage_capabilities.v1.json) — machine-readable list of the 14 adopted language capability families and their maturity.
- [Execution Trace v1](REAPER_EXECUTION_TRACE_V1.md) — bounded source-mapped evidence stream; backend emission hooks remain incomplete.
- [Reaper System Features](REAPER_SYSTEM_FEATURES_V1.md) — bounded systems-language contracts and maturity.
- [Application Foundation 2026](APPLICATION_FOUNDATION_2026.md) — owner-specific identity, agent, approval, budget, local-first, resilience, observability and delivery contracts with explicit host-integration gates.
- [DABI64 Desktop Host](DABI64_DESKTOP_HOST_V1.md) — desktop ABI and host-provider boundary.
- [Native Store Intrinsics v1 RFC](RFC_NATIVE_STORE_V1.md) — proposed `store.*` API, StoreHost ABI, SQLite adapter profile and conformance gates; specification only.
- [Hardware Workspace v1](HARDWARE_WORKSPACE_V1.md) — executable Reaper contracts for target profiles, manifests, memory maps, resource budgets, inspection IR, simulator plans, captured debugging and authorization preflight.
- [Firmware Backend v1](REAPER_FIRMWARE_BACKEND_V1.md) — fifteen Reaper firmware domains and a versioned, capability-gated adapter ABI for full-image update, read-back and rollback.

- [Game Engine & HopeYouRise Portfolio v1](GAME_ENGINE_AND_HYR_PORTFOLIO_V1.md) — consolidated ownership, HYR C17 maturity, Reaper policies, DAK host boundaries, Potreby adapter and 0–100 roadmap.
- [Unified Capability Federation v1](REAPER_CAPABILITY_FEDERATION_V1.md) — evidence-governed maturity map for visual, game, audio, interoperability and self-improvement capabilities.

## Developer experience

- [Reaper UI/UX Foundry v1](REAPER_UI_UX_FOUNDRY_V1.md) — Reaper-native application manifest, Tk/ttk renderer, accessible HTML preview, 233-tool catalogue and C17 flex layout.

- [Studio Adaptive Experience v1](STUDIO_ADAPTIVE_EXPERIENCE_V1.md) — 25 executable Reaper policy contracts for contextual UI, spatial behavior, multimodal interaction, privacy, snapshots, eco-rendering and WAL-gated rollback.
- [Studio Dimension Constructors v1](STUDIO_DIMENSION_CONSTRUCTORS_V1.md) — twenty Reaper-native semantic UI constructors with C17 geometry primitives, accessibility, responsive layout and host capability boundaries.
- [Graphics Minimums v1](GRAPHICS_MINIMUMS_V1.md) — 22 compact Reaper-native visual atoms for renderer-independent scene composition and native-host embedding.
- [System Graphics Minimums v1](SYSTEM_GRAPHICS_MINIMUMS_V1.md) — 23 system-level Reaper widgets including windows, title bars, rows, text lines, buttons, inputs, menus, dialogs and notifications.
- [Studio Experience Engine 2026](REAPER_STUDIO_EXPERIENCE_ENGINE_2026.md) — shared Studio shell, semantic view model and evidence-governed experience evolution.
- [Studio Portfolio Workspace v1](REAPER_STUDIO_PORTFOLIO_WORKSPACE_V1.md) — native Reaper control room for nine linked repositories, maturity-aware capabilities and explicit local host adapters.

- [Studio and IDE](REAPER_IDE.md) — current LSP/DAP transport and supported protocol slice.
- [Reaper Studio Backend v1](REAPER_STUDIO_BACKEND_V1.md) — local-first project/document services, Reaper-owned operation policy, capability truth and native-host integration gates.
- [Examples](../examples/README.md) — runnable and illustrative language examples with implementation boundaries.
- [Applications](../applications/README.md) — application-layer source and build guidance.
- [Frameworks](../frameworks/README.md) — framework catalogue and maturity.
- [Jora final six frameworks](JORA_FINAL_FRAMEWORKS_V1.md) — canonical public family registry and neural-generation ownership.
- [Framework Federation v2](REAPER_FRAMEWORK_FEDERATION_V2.md) — six-family C ABI v2, operation-contract migration and legacy lookup aliases.
- [Kontexa](../kontexa/README.md) — documentation translation subsystem.
- [PLAGUE](PLAGUE.md) — repository evolution framework and bounded automation policy.
- [Prism / Base / Delocator Plan v1](PLAGUE_PRISM_DELOCATOR_V1.md) — Reaper-native descriptor validation, lazy saturation closure, deterministic dependency planning and bounded Base lifecycle transitions.

## Language and toolchain continuity

- [VHS Language Society v1](VHS_LANGUAGE_SOCIETY_V1.md) — shared task memory and evidence-led evolution across Reaper, Pytyliki, VENTU and OPLAG.

## Verification and governance

- [Ivan-VHS ecosystem architecture v1](IVAN_VHS_ECOSYSTEM_ARCHITECTURE_V1.md) — eight-repository ownership, module boundaries, contract exchange, compatibility, CI and documentation standards.

- [Architecture Decision Records](adr/README.md) — accepted changes to ownership and public contracts.
- [Implementation roadmap](IMPLEMENTATION_ROADMAP.md) — staged native compiler/runtime work.
- [Documentation information architecture](INFORMATION_ARCHITECTURE.md) — complete subject map.
- [Contribution guide](../CONTRIBUTING.md) · [Security policy](../SECURITY.md).

## Semantic authority and maturity

For the currently specified `.rpr` slice, the normative sources are [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md), `language/semantic_core.v1.json`, the grammar profile and the [versioned conformance corpus](../conformance/README.md). The Reaper-only decision prohibits Python as runtime, oracle, IDE host, test runner or build dependency. Existing Python sources are frozen removal inventory, not an accepted implementation. The Reaper-authored self-host pipeline and native editor services remain incomplete; read the [self-hosting transition contract](REAPER_ONLY_SELF_HOSTING_V1_RU.md) and [migration roadmap](REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md) before treating a compiler milestone as delivered.

- [Self-hosted compiler and backend architecture v1](SELF_HOSTED_COMPILER_AND_BACKEND_V1.md) — canonical Typed IR, verified MIR, bytecode/native backends, ABI/object/linking design, Reaper bootstrap and language ownership across the ecosystem.

## Spec and Plan IR conformance

- [Plan IR conformance suite](../spec/conformance/plan-ir/index.v1.json) — valid/invalid fixtures, stable diagnostics and deterministic ordering.
- [RFC template](RFC_TEMPLATE.md) — required evidence and compatibility sections for language/IR changes.
- [Changelog](../CHANGELOG.md) — candidate and published release history.

## Key pages
- [NEXUS system-service boundaries](NEXUS_SYSTEM_SERVICE_BOUNDARIES_V1.md) — service ownership and evidence limits.
- [Platform evidence contract](PLATFORM_EVIDENCE_CONTRACT.md) — versioned WHEA/EDAC event envelopes and trust boundaries.
- [NTSR / КНФ-20 scientific corpus review](https://github.com/Ivan-VHS/DAK/blob/main/docs/SCIENTIFIC_CORPUS_REVISION_STANDARD_V1.md) — terminology, formal assumptions, proof/evidence boundaries, conformance reproducibility and semantic compaction for language, IR and ABI claims (dependency: DAK #282).

- [Semantic domain lexicons v1](SEMANTIC_LEXICONS_V1.md) — five ordered, exact 20-entry metadata columns and Reaper-native validation.
- [Semantic Vocabulary Engine v1](SEMANTIC_VOCABULARY_V1.md) — eight Reaper-native 20-entry English vocabulary profiles with exact lookup and Tree-walk / VM validation.
- [Semantic domain ecosystem v1](SEMANTIC_DOMAIN_ECOSYSTEM_V1.md) — ownership and evidence boundaries across Reaper, Duck, VentuSample, Pytyliki, OPlague and Kaskad.
- [Features and maturity](FEATURES.md)
- [Expressive Precision: Syntax Design Rules v1](EXPRESSIVE_PRECISION_SYNTAX_V1.md) — concise composition, exact aliases, reusable flow, grammar stability and evidence gates for syntax evolution.
- [Computation Models v1](COMPUTATION_MODELS_V1.md) — maps fifteen flow, graph, state, effect, provenance, capability and DSP model families onto canonical Reaper semantics without creating competing syntax.
- [Psychoporter Engineering Code function categories](FUNCTION_ARCHITECTURE_CATEGORIES.md)
- [Полная спецификация языка Reaper v1](REAPER_LANGUAGE_COMPLETE_SPEC_V1_RU.md) — язык от исходного текста до runtime/backend, типы, эффекты, память, IR, безопасность, тестирование и межрепозиторные границы.
- [HARW v1](HARW_V1.md) — Reaper-native JSON-complete typed value and append-only event stream format, framing, CRC32C, schema/dictionary epochs, graph links, indexes, checkpoints and migration gates.
- [Reaper Stream Processing v1](REAPER_STREAM_PROCESSING_V1.md) — proposed `|>`/`stage`/`let`/`->` profile, ten typed stages, symbolic descriptor registry and Lyapunov/projection contracts; not part of Semantic Core v1 yet.
- [Rupture Symbolic Backend v1](REAPER_RUPTURE_BACKEND_V1.md) — isolated symbolic frontend, lossless token/source contract, mathematical and operation registries, typed action composition, manifests and verified-lowering gates; parser admission remains specified.
- [Reaper Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) — normative language behavior, implementation authority, Typed AST / IR boundaries and conformance gates.
- [Reaper .rpr Grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md) — exact EBNF and lexer profile for currently accepted source syntax.
- [Repository OS Integration v1](REAPER_REPOSITORY_OS_V1.md) — canonical engineering/package ontology, evidence contracts, KnowledgeIR, PlanIR, lifecycle policy and gated auto-promotion.
- [Reaper IR v1](REAPER_IR_V1.md) — existing Reaper-native basic-block record, CFG verifier invariants and migration limits.
- [GENREFLOW domain v1](GENREFLOW_DOMAIN_V1.md) — genre contracts, ownership across Reaper/VentuSample/Pytyliki/Duck, MIDI boundary and bootstrap maturity.
- [Conformance corpus](../conformance/README.md) — versioned golden and differential seed suite.
- [Semantic Core migration roadmap](REAPER_SEMANTIC_CORE_MIGRATION_ROADMAP.md) — evidence-based status for the fifteen workstreams and staged acceptance gates.
- [Early Mathematics Semantics v1](EARLY_MATHEMATICS_SEMANTICS_V1.md) — exact quantity, counting, part–whole, rational, measurement, geometry, pattern and time semantics; specified only.
- [System Features ADR](ADR_SYSTEM_FEATURES_V1.md) — native ABI decisions and language integration gates.
- [Snapshot integrity audit capability](SNAPSHOT_INTEGRITY_CAPABILITY.md) — bounded, read-only aggregate snapshot checks and transient no-persist comparison.
- [Snapshot integrity ADR](ADR_SNAPSHOT_INTEGRITY.md) — implementation scope and language-integration boundary.
- [Architecture foundation: 66 concepts](REAPER_ARCHITECTURE_FOUNDATION_66.md) — native C17 registry, nine architectural layers, dependency graph validation and deterministic ordering.
- [Dependency-First Flow v1](DEPENDENCY_FIRST_FLOW_V1.md) — Reaper's flow-first source contract, typed dependency identities, deterministic planning and provenance explanations.
- [Semantic Hypergraph and Source Map](SEMANTIC_HYPERGRAPH_AND_SOURCE_MAP.md) — typed graph sidecar, content addressing, validation and implementation boundaries.
- [Semantic Graph Store v1](SEMANTIC_GRAPH_STORE_V1.md) — SQLite/WAL snapshots, optimistic revisions, integrity verification and deterministic downstream invalidation.
- [Foundational frameworks 1–5](FOUNDATIONAL_FRAMEWORKS_V1.md) — executable Reaper contracts for Framework frame, Platform, Environment, Infrastructure and Architecture.
- [Environment Modifier+ v1](ENVIRONMENT_MODIFIER_PLUS_V1.md) — explicit task-to-environment adaptation plans, approval gates, preview, verification and rollback.
- [Workframe creation and autoscaling v1](WORKFRAME_AUTOSCALING_V1.md) — 60 versioned frame/workframe kinds, deterministic plan generation and bounded scaling.
- [Hardware language track](HARDWARE_LANGUAGE.md)
- [Processor Engineering Platform v1](PROCESSOR_ENGINEERING_PLATFORM.md) — processor project manifests, Pytyliki host evidence, target/ABI resource admission and the scalar-C17 host AOT workbench boundary.
- [Pytyliki Processor Fabric bridge v1](PYTYLIKI_PROCESSOR_FABRIC_BRIDGE.md) — PPF/evidence import, source-span preservation, typed resource ownership and separate processor backend gates.
- [Processor Fabric typed IR v1](PROCESSOR_FABRIC_TYPED_IR.md) — Reaper-owned type/effect/ownership binding and verified SemanticGraph sidecar; distinct from stack VM bytecode.
- [Processor backend prototypes v1](PROCESSOR_BACKENDS_V1.md) — independent RV32I assembler/linker/emulator, combinational RTL and bounded formal-equivalence prototypes with explicit qualification boundaries.
- [Typed Registry v1](TYPED_REGISTRY.md) — Reaper-native type, layout, platform, ABI, effect and capability contracts.
- [Neural Systems Contract v1](NEURAL_SYSTEMS_CONTRACT_V1.md) — bounded dense neural inference/training, deterministic contracts and the twenty-profile architecture catalog.
- [Neuro Hardware Functions v1](NEURO_HARDWARE_FUNCTIONS_V1.md) — deterministic thermal, PCB, power-budget, compatibility, trace-debugging and aggregation functions.
- [RVoid Transformer Architecture v1](../domains/rvoid/docs/TRANSFORMER_ARCHITECTURE_V1.md) — decoder-only Transformer model descriptor, GQA/RMSNorm/RoPE/SwiGLU shape constraints, parameter estimation and artifact-binding boundary.
- [System Runtime ABI v1](SYSTEM_RUNTIME_ABI_V1.md)
- [Framework catalogue](../frameworks/catalog.v1.json) — central index of known Reaper framework families, source entry points, PR states and dependencies.
- [Aesthetic & Architecture Evolution](AESTHETIC_EVOLUTION.md) — typed aesthetic profiles and controlled architecture/design/source evolution.
- [Programming Code Engine v1](PROGRAMMING_CODE_ENGINE_V1.md) — shared 20-capability code lifecycle registry, ownership and backend maturity boundaries.
- [IVHS Self-Evolving Ecosystem v1](IVHS_SELF_EVOLVING_ECOSYSTEM_V1.md) — 30 Reaper-native specialist profiles, deterministic routing, evidence/improvement ledgers, task lifecycle and gated handoff envelopes.
- [Native evolution apply engine](REAPER_AUTONOMOUS_EVOLUTION.md) — signed grant, isolated workspace, topic-branch publication, audit and rollback contract.
- [PLAGUE v1 bounded evolution policy](PLAGUE_FOUNDATION_V1.md)
- [Mora archive contracts](MORA_ARCHIVE_CONTRACTS.md) — executable `.rpr` validators, record layouts, provenance rules and offline regression fixture.
- [Early mathematics contracts](EARLY_MATH_CONTRACTS.md) — cardinality, one-to-one pairing, lossless partitions, balanced sharing and number composition.
- [Mathematical research contracts v1](MATHEMATICAL_RESEARCH_CONTRACTS_V1.md) — 51 typed contracts across 17 open-problem domains, mapped to bounded Pytyliki C11 kernels.
- [AXIOM Computational Runtime v1](AXIOM_COMPUTATIONAL_RUNTIME_V1.md) — Reaper-native probabilistic-value records, covariance-aware moment propagation, intervals, constraints, Pareto filtering and precision decisions.
- [NEXUS federation profile](NEXUS_FEDERATION_PROFILE_V1.md) — Reaper ownership, peer contracts and compatibility boundaries.
- [Reaper Backend Federation v1](REAPER_BACKEND_FEDERATION_V1.md) — canonical typed backend envelope, six repository bindings, capability/effect ownership, resource budgets and local-first execution rules.

## Duck platform contracts

- [Duck desktop and boot policy contracts v1](DAK_DESKTOP_BOOT_CONTRACTS_V1.md) — proposed Reaper contract groups for native desktop sessions, display surfaces, portals, boot adapters, trust evidence and recovery. This is a specification; source modules and runtime enforcement are not yet delivered.
- [Duck native desktop and Duck Boot architecture v1](https://github.com/Ivan-VHS/DAK/blob/main/docs/DESKTOP_AND_DAKBOOT_ARCHITECTURE_V1.md) — canonical OS-owned architecture and implementation gates.
- [Duck naming canon](../federation/DAK_NAMING_CANON.md) — user-facing product name versus stable DAK repository and compatibility identifiers.

## Browse by topic

- [Language and toolchain](clusters/language-toolchain.md)
- [Native build cache v1](NATIVE_BUILD_CACHE_V1.md) — content-addressed cache for the existing native C17 single-source backend.
- [Architecture and systems](clusters/architecture-systems.md)
- [Studio and IDE](clusters/studio-ide-ui.md)
- [Quality and evidence](clusters/quality-evidence.md)
- [Federation and integration](clusters/federation-integration.md)
- [Planning and governance](clusters/planning-governance.md)

## Shared engineering rules

- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Engineering evolution framework](ENGINEERING_EVOLUTION_FRAMEWORK.md)
- [Repository evolution directives](REPOSITORY_EVOLUTION_DIRECTIVES.md)

## Evidence and maturity

The Python reference runtime is the current behavioral baseline. Canonical IR and the selectable bytecode VM are implemented in that reference track; native C17 is partial and is not feature-equivalent. Runtime quotas are guardrails, not a security sandbox. Hardware descriptions do not automatically grant physical device access.

- [Engine Foundry v1](ENGINE_FOUNDRY_V1.md) — twenty Reaper-native engine entry points, bounded registry, lifecycle and cooperative dispatch.
- [System Functions v1](SYSTEM_FUNCTIONS.md) — bounded runtime APIs, guarantees and implementation limits.

## Visual shell architecture

- [Reaper Native Visual Shell v1](REAPER_NATIVE_VISUAL_SHELL_V1.md) — versioned OKLCH, APCA-adapter, CVD, glass/button descriptors, motion budgets, Reaper contracts and host capability boundaries.
- [Native Visual Shell Next-10 forecast](engineering/next10/reaper-native-visual-shell-v1.md) — staged implementation, dependencies, validation gates and renderer risks.

## Repository structure

- [Repository structure profile](REPOSITORY_STRUCTURE_PROFILE.md) — maps the shared standard to Reaper language sources, runtime/compiler, native interfaces, registries and tests.

## Human continuity research

- [HC-CRG policy core v1](HC_CRG_POLICY_V1.md) — voluntary participation, evidence maturity, lifecycle review gates and explicit separation from biological device operation.

- [Resource Handles, File I/O and SQLite Runtime v1](RESOURCE_HANDLE_IO_SQLITE_IR_RUNTIME_V1.md) — versioned HIR/MIR resource types, ownership, Path, block I/O, SQLite, transaction cleanup and C17 bootstrap contract.

- [Reaper UI Runtime v1](REAPER_UI_RUNTIME_V1.md) — retained scene graph, layout, renderer ABI and native-host boundaries.
