# Reaper documentation

Reaper is a flow-first systems programming language with a Python reference runtime, Windows Studio and a partial native C17 implementation. This index separates language contracts, tooling boundaries and roadmap material.

## Start here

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

## Contribution and security

See [CONTRIBUTING.md](../CONTRIBUTING.md) for tests and review expectations and [SECURITY.md](../SECURITY.md) for repository security policy.

## Normative documentation standard

[Unified documentation and semantics standard](UNIFIED_DOCUMENTATION_STANDARD.md) defines the shared terminology, capability maturity, runtime states, verification outcomes, evidence rules, localization requirements and documentation acceptance criteria. It is normative for this repository; project-specific architecture and implementation evidence remain authoritative for the product itself.

| File | Purpose |
|---|---|
| [VISUAL_DOCUMENTATION.md](VISUAL_DOCUMENTATION.md) | README graphics, SVG/raster assets, typography, Markdown/MDX, diagrams and rendering rules |
| [CODEX_66_SHOWCASE.md](CODEX_66_SHOWCASE.md) | native CODEX-66 browser, local completion/navigation and honest feature status |
| [IDE_666_IMPLEMENTATION.md](IDE_666_IMPLEMENTATION.md) | Studio IDE contract, canonical rule numbering and acceptance gates |
| [REAPER_IDE.md](REAPER_IDE.md) | LSP/DAP protocol services, shipped editor capabilities and limitations |
| [LSP_SEMANTIC_TOKENS.md](LSP_SEMANTIC_TOKENS.md) | LSP semantic token legend, encoding and lexical limits |
| [PROGRAM_CATALOG_1000.md](PROGRAM_CATALOG_1000.md) | adoption map, implementation status and verified first-wave capabilities |
| [NOO_TAH.md](NOO_TAH.md) | official Node.js runtime management, V8/libuv, npm, Inspector and Studio bridge |
| [KORA.md](KORA.md) |
| [APP_SUITE.md](APP_SUITE.md) | Fifteen first-party JSON applications, Reaper entry points, CLI and integration boundaries | 66 standard-library functions in seven manifest-backed modules |
| [UI_MOTION.md](UI_MOTION.md) | accessible, persisted motion preferences and reduced-motion limits |
| [ANATIDAE_MOTION_CONSTITUTION.md](ANATIDAE_MOTION_CONSTITUTION.md) | shared white/blue/red desktop motion and surface profile |
| [PLUGINS.md](PLUGINS.md) | internal plugin host and extension lifecycle |
| [INTERNAL_PRODUCTS.md](INTERNAL_PRODUCTS.md) | integrated product catalogue and service contracts |
| [FEATURES.md](FEATURES.md) | shipped, reference and proposed capability matrix |
| [ARCHITECTURE.md](ARCHITECTURE.md) | runtime and compiler stages |
| [SEMANTIC_IR.md](SEMANTIC_IR.md) | versioned semantic graph IR, source spans, lowering, type contracts and diagnostics |
| [NATIVE_COMPILER.md](NATIVE_COMPILER.md) | checked scalar AOT compilation to C17 and the host toolchain |
| [BAV.md](BAV.md) | unified Java/Reaper Beelzebul security pipeline, canonical 66-rule policy and Java SAST guard |
| [HARDWARE_LANGUAGE.md](HARDWARE_LANGUAGE.md) | systems-language architecture, MMIO contract, Studio hardware workbench and migration gates |
| [DUCKOS_TARGET.md](DUCKOS_TARGET.md) | evidence-based freestanding DuckOS target profile, native compiler blockers and promotion gates |
| [NATIVE_COMPILER.md](NATIVE_COMPILER.md) | statically checked scalar AOT compilation to C17 and the host toolchain |
| [ENGINEERING.md](ENGINEERING.md) | quality, effect and release gates |
| [DIVISION_ENGINE.md](DIVISION_ENGINE.md) | checked division and workload allocation |
| [REAPER_813_FEATURE_ARCHITECTURE.md](REAPER_813_FEATURE_ARCHITECTURE.md) | proposal ID ranges and registry boundaries |
| [REAPER_PARSER_M1.md](REAPER_PARSER_M1.md) | native parser acceptance |
| [RUNTIME_PLATFORM.md](RUNTIME_PLATFORM.md) | Python runtime boundaries |
| [STREAMING_RUNTIME.md](STREAMING_RUNTIME.md) | typed Result values, bounded fused streams, aggregation and native AOT boundary |
| [REAPER_UNIFIED_ARCHITECTURE.md](REAPER_UNIFIED_ARCHITECTURE.md) | native destination and language invariants |
| [MOST_LANGUAGE_SPEC.md](MOST_LANGUAGE_SPEC.md) | exact Russian aliases |
| [PROJECT_FEDERATION_MATRIX.md](PROJECT_FEDERATION_MATRIX.md) | peer-project boundaries and integrations |
| [FEDERATED_INTEGRATION.md](FEDERATED_INTEGRATION.md) | OCTA-8 specialist mesh versus DuckOS host integration boundaries |
| [DUCKOS_HARDWARE_AUDIT.md](DUCKOS_HARDWARE_AUDIT.md) | read-only DuckOS hardware snapshot validation and diagnostic report contract |
| [THREADS_AND_FEDERATION.md](THREADS_AND_FEDERATION.md) | implementation and integration evidence |
| [DUCKOS_RITUAL_TRAP_WORKFLOW.md](DUCKOS_RITUAL_TRAP_WORKFLOW.md) | DuckOS Concrete Thump timing worksheet; no audio runtime integration |
| [ATOMIC_QUANTUM_133.md](ATOMIC_QUANTUM_133.md) | 133 stable operation IDs, eight tested classical simulation kernels and hardware boundary |
| [../LANGUAGE.md](../LANGUAGE.md) | syntax quick reference |\n| [POLYGLOT_CAPABILITY_LAYER.md](POLYGLOT_CAPABILITY_LAYER.md) | capability mapping inspired by 15 industrial languages, implementation status and migration gates |
| [../editors/vscode/README.md](../editors/vscode/README.md) | editor grammar and external protocol-service notes |

## Security policy contract

[BAV policy runtime contract](BAV_POLICY_RUNTIME_CONTRACT.md) specifies Reaper's future deterministic/native policy-evaluation boundary for DuckOS BAV. It is a specification, not a shipped runtime.

## Start with the owning contract

- [Features](FEATURES.md) — current feature inventory and maturity.
- [Architecture](ARCHITECTURE.md) — implemented runtime structure and data flow.
- [Hardware Language](HARDWARE_LANGUAGE.md) — staged systems-language and hardware track.
- [Declarative file formats and extension registry](FILE_FORMATS_AND_EXTENSIONS_V1.md) — eleven Reaper-owned format specifications, their invariants, dependencies and implementation sequence; the DuckOS-owned .bav bundle remains external.
- [Java Capability Adoption](JAVA_CAPABILITY_ADOPTION.md) — clean-room capability map, 2026 Java baseline, licensing rules and staged Reaper integration.
- [Reaper IDE](REAPER_IDE.md) — Studio and language-tool boundaries.
- [NOO TAH](NOO_TAH.md) — Node.js process integration.
- [Kora](KORA.md) — optional standard-library helpers.
- [Defensive security doctrine and BAV context taxonomy](DEFENSIVE_SECURITY_DOCTRINE.md) — read-only repository assurance, context-only labels and the DuckOS .bav bundle boundary.
- [Contributing](../CONTRIBUTING.md) — local validation and review expectations.

## Motion and embedded graphics

[Motion Constitution v2026](MOTION_CONSTITUTION_V2026.md) is the shared source for timing/easing tokens, adaptive motion, reduced-motion precedence, themes, the 2×2/focus-scene lab layout, SVG/Canvas telemetry rules and the four-domain capability matrix. [UI_MOTION.md](UI_MOTION.md) records the native behavior implemented in this repository; planned showcase features are not reported as shipped.


## Bounded 500 UAH allocation reference

- [Multilingual specification](RESOURCE_ALLOCATION_500_UAH.md) — bounded budget model, scenarios and operating rules.
- [Offline interactive simulator](resource-allocation-500-uah.html) — adjust category amounts and see the remainder or overrun.
- [Example JSON](../examples/resource-allocation-500-uah.json) and [JSON Schema](../schemas/resource-allocation.v1.schema.json).

This is an illustrative personal-budgeting reference, not a claim that the host project manages payments or live retail prices.


## Language quality

[Language and editorial quality](LANGUAGE_QUALITY.md) — orthography, punctuation, lexical precision, syntax, multilingual review and conservative prose checks.


## Project-specific engineering profile

[IVAN_VHS_ENGINEERING_PROFILE.md](IVAN_VHS_ENGINEERING_PROFILE.md) translates the project's direction into concrete architecture boundaries, implementation priorities, human-readable code conventions and acceptance tests. It is a development contract; it does not mark planned work as implemented.


## Additional desktop profile

[Mora Amber design system](MORA_AMBER_DESIGN_SYSTEM.md) describes the shared warm palette and its contrast, material and motion constraints for the Reaper Studio workbench.


## Cross-project engineering

- [Engineering Evolution Framework](ENGINEERING_EVOLUTION_FRAMEWORK.md) — shared machine-readable 20-domain contract, 40 practices and 20 execution directives.
- [Repository-wide implementation directives](REPOSITORY_EVOLUTION_DIRECTIVES.md) — the 20 requested directions, their engineering meaning and acceptance rules.

## Current ecosystem engineering baseline

[ECOSYSTEM_ENGINEERING_STANDARD.md](https://github.com/Ivan-VHS/DuckOS/blob/main/docs/ECOSYSTEM_ENGINEERING_STANDARD.md) defines the current five-repository ownership map, stack-specific build/test commands, shared quality requirements, audit sequence and release gates. It complements this repository's own architecture and engineering contracts; source, tests and CI remain the evidence for implementation status.


## DuckOS native target

[DuckOS Native Target Profile](DUCKOS_NATIVE_TARGET_PROFILE.md) defines Reaper's compiler, runtime, ABI, freestanding and validation obligations for the DuckOS target. The larger cross-project migration plan remains owned by DuckOS.
