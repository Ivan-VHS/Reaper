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
- [Foundational frameworks v1](FOUNDATIONAL_FRAMEWORKS_V1.md) — executable Scaffold, Platform, Environment, Infrastructure and Architecture contracts.
- [Foundational frameworks 6–10](FOUNDATIONAL_FRAMEWORKS_6_10.md) — Basis, Foundation, Root, Skeleton and Backbone contracts with Reaper execution tests.
- [Foundational frameworks 11–15](FOUNDATIONAL_FRAMEWORKS_11_15.md) — typed aggregates, construction plans, peer federation, extensions and shell-boundary contracts.
- [Foundational frameworks 16–20](FOUNDATIONAL_FRAMEWORKS_16_20.md) — runtime lifecycle, execution context, engine routes, kernel ABI and library compatibility.
- [Foundational frameworks 21–25](FOUNDATIONAL_FRAMEWORKS_21_25.md) — toolset, tooling probes, toolkit bundles, package graphs and stack profiles.
- [Foundational frameworks 26–30](FOUNDATIONAL_FRAMEWORKS_26_30.md) — technology stacks, templates, Skeleton alias, boilerplate and base language layer.
- [Foundational frameworks 31–35](FOUNDATIONAL_FRAMEWORKS_31_35.md) — subsystem layers, middleware, integration envelopes, containers and host boundaries.
- [Foundational frameworks 36–40](FOUNDATIONAL_FRAMEWORKS_36_40.md) — source context, typed value models, patterns, paradigms and concept graph.
- [Foundational frameworks 41–45](FOUNDATIONAL_FRAMEWORKS_41_45.md) — engineering methodology, approaches, system manifests, subsystems and .rpr module contracts.
- [Foundational frameworks 46–50](FOUNDATIONAL_FRAMEWORKS_46_50.md) — components, blocks, graph nodes, interfaces and transport protocols.
- [Foundational frameworks 51–55](FOUNDATIONAL_FRAMEWORKS_51_55.md) — standards, policy controls, specifications, schemas and coverage matrices.
- [Foundational frameworks 56–60](FOUNDATIONAL_FRAMEWORKS_56_60.md) — coordinate grids, subsystem contours, trust perimeters, working environments and workspaces.
- [Foundational frameworks 61–65](FOUNDATIONAL_FRAMEWORKS_61_65.md) — bridgeheads, stable anchors, baselines, resilience structure and hardware/software targets.
- [Foundational framework 66 — Software Framework](FOUNDATIONAL_FRAMEWORKS_66.md) — umbrella manifest and integration contract for all sixty-six foundations.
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
