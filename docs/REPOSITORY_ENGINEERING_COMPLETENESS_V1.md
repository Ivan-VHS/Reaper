# Repository Engineering Completeness Profile — Reaper

**Repository:** [Ivan-VHS/Reaper](https://github.com/Ivan-VHS/Reaper)  
**Profile status:** baseline adopted on an integration branch; merge and green CI are required before treating it as part of `main`.  
**Project scope:** Flow-first programming language, semantic core and multi-surface compiler toolchain; canonical source profiles include .rpr and .ka.

This profile turns the repository-wide 0→100 engineering standard into a local, inspectable acceptance map. It is an index and control document, not a replacement for the architecture, implementation, safety, language, research or release specifications owned by this project.

## Canonical entry points

- [Project overview](../README.md)
- [Architecture](../ARCHITECTURE.md)
- [Getting started and build instructions](../GETTING_STARTED.md)
- [Version history](../CHANGELOG.md)
- [Unified documentation standard](UNIFIED_DOCUMENTATION_STANDARD.md)
- [Machine-readable completeness contract](../repository-completeness.v1.json)
- [Executable profile validator](../tools/verify_repository_completeness.py)

Build and test commands remain owned by the project getting-started guide and native CI workflows. This profile deliberately does not invent replacement commands or claim that a command was run locally.

## Living knowledge engine

The local textbook is backed by a project-specific knowledge layer:

- [Knowledge map](KNOWLEDGE_MAP.md) — human-readable entry point and reading routes.
- [Document graph](../.knowledge/graph.json) — canonical documents and their relationships.
- [Learning paths](../.knowledge/curriculum.yaml) — newcomer, contributor and maintainer progression.
- [Glossary](../.knowledge/glossary.toml) — canonical language and compiler terminology.
- [Knowledge CLI](../tools/repository_knowledge.py) — local graph validation and Markdown search.

Run `python tools/repository_knowledge.py verify` to validate paths, relationships, learning paths and glossary entries. The curriculum uses the JSON subset of YAML 1.2, avoiding an additional YAML dependency. Interactive compiler labs or browser sandboxes remain optional, target-specific features rather than mandatory infrastructure for every language surface.

## Project map

The directories below are the current architectural landmarks, not a mandate to flatten or rename the codebase:

- [`reaper/`](../reaper/)
- [`src/`](../src/)
- [`include/`](../include/)
- [`stdlib/`](../stdlib/)
- [`studio/`](../studio/)
- [`targets/`](../targets/)
- [`tests/`](../tests/)
- [`tools/`](../tools/)
- [`scripts/`](../scripts/)

Project boundary and evidence rule: Keep grammar, semantics, compiler, runtime, ABI and Studio behavior as separate owned contracts. The Python reference runtime, native C17 implementation and host IDE remain distinct maturity surfaces; no unsupported parity claim.

## Operational standard

### 1. Living handbook and source of truth

Documentation is versioned with code. The README is the portal; the architecture and getting-started guides describe the actual project; the local documentation standard delegates common editorial and maturity rules. Language/API examples must be extracted from or tested against real implementations before being labelled executable. A proposed design, roadmap item or specification is not evidence of implementation.

### 2. Navigation and information architecture

Every new subsystem must be reachable from the project documentation index or the owning subsystem document. Keep one canonical explanation per contract and link to it rather than copying it into multiple files. Update links and navigation in the same change that moves or renames a document.

### 3. Branches, review and integration

Use one focused branch per coherent change (`feat/*`, `fix/*`, `refactor/*`, `docs/*`, `chore/*`). A change is integration-ready only after its relevant project checks, documentation checks and review requirements pass. Merge automation may request auto-merge; GitHub repository rules and required checks remain authoritative. This profile does not assert that branch protection has been configured.

### 4. Strengthening existing implementation

Before changing a behavior, identify its owner and current tests. Preserve public contracts, bounds, error behavior, data formats and project-specific safety boundaries. Prefer a small compatible change with regression coverage over a broad rewrite. Consolidate duplicate logic only when ownership and semantics are equivalent.

### 5. Verifiability

Use the existing project-native CI, static analysis, unit/integration tests, conformance checks and domain-specific evidence. Documentation links and this profile's required paths are checked by the new lightweight validator. That validator checks repository structure only; it does not replace product tests, security review, performance measurement, mathematical proof or platform qualification.

### 6. Stage closure: what “100%” means

100% is scoped to a named development stage, not to the lifetime of the project. Close a stage only when:
- every feature promised for that stage has an implementation owner and acceptance evidence;
- applicable tests, static checks and reproducibility checks pass;
- documentation, navigation and examples match the current implementation;
- version and release notes identify the delivered state;
- temporary files, dead links and unexplained stubs are removed or explicitly tracked;
- remaining work is recorded as future scope rather than hidden inside a “complete” claim.

### 7. Versioning and releases

Maintain the changelog with user-visible and contract-level changes. Use the version/tag policy already enforced by the project release workflow. Breaking changes, migrations, compatibility boundaries and build artifacts must be described in the owning release documentation. A tag or successful packaging job does not by itself prove functional completeness.

### 8. Additional materials, graphics and design

Keep schemas, fixtures, ADRs, reference data, diagrams and templates beside their owning documentation area. Prefer source-controlled diagrams (for example Mermaid) where they improve reviewability. UI and visual assets must follow the project's existing design-system and accessibility contracts; this profile introduces no competing palette or component library.

### 9. Micro-tools and local automation

Small tools belong in the existing `tools/` or `scripts/` areas. Each tool must have a bounded responsibility, deterministic output where practical, explicit read/write behavior, useful exit codes and a documented invocation. Avoid adding a dependency-heavy tool for a check that can be done with the standard library or an existing project tool.

## Existing automated gates

The following workflows are the current project-owned checks. Their presence is structurally verified; their latest run result must be checked in GitHub Actions for the branch or commit being accepted.

### Verification
- [`.github/workflows/ci.yml`](../.github/workflows/ci.yml)
- [`.github/workflows/repository-quality.yml`](../.github/workflows/repository-quality.yml)
- [`.github/workflows/repository-structure.yml`](../.github/workflows/repository-structure.yml)
- [`.github/workflows/completeness-check.yml`](../.github/workflows/completeness-check.yml)
- [`.github/workflows/workflow-static-analysis.yml`](../.github/workflows/workflow-static-analysis.yml)
- [`.github/workflows/codeql.yml`](../.github/workflows/codeql.yml)
- [`.github/workflows/native-c17-evidence.yml`](../.github/workflows/native-c17-evidence.yml)

### Publication and releases
- [`.github/workflows/desktop-build.yml`](../.github/workflows/desktop-build.yml)
- [`.github/workflows/publish-delivery.yml`](../.github/workflows/publish-delivery.yml)

### Governance and merge control
- [`.github/workflows/merge-conveyor.yml`](../.github/workflows/merge-conveyor.yml)
- [`.github/workflows/independent-review-gate.yml`](../.github/workflows/independent-review-gate.yml)
- [`.github/workflows/verified-auto-merge.yml`](../.github/workflows/verified-auto-merge.yml)

## Acceptance procedure

1. Read the project-specific entry points above before changing architecture or public behavior.
2. Update the owning specification, implementation and tests together.
3. Run the relevant project-native commands from `GETTING_STARTED.md` and the matching CI workflows.
4. Run `python tools/verify_repository_completeness.py` to validate this map, its path references and its local handbook links.
5. Review the diff for scope, security, licensing, compatibility, naming and documentation drift.
6. Merge only when the pull request's required checks and review policy are satisfied; record the shipped change in `CHANGELOG.md`.

## Scope and limits

A passing profile check proves only that the declared entry points, directories, workflows and handbook links exist. It does **not** prove that every subsystem is complete, that every test passes, that all releases are reproducible or that external repository settings are configured. Those claims require current, commit-specific evidence from the relevant gates.

The machine-readable contract is [`repository-completeness.v1.json`](../repository-completeness.v1.json); the validator is [`verify_repository_completeness.py`](../tools/verify_repository_completeness.py). Update this profile and the manifest whenever a canonical path or workflow changes.
