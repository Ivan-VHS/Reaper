# Reaper Global Native Builder — NeuroForge 456

**Contract:** `reaper.global-native-builder-neuroforge.v1`  
**Implementation:** Reaper `.rpr` orchestration + bounded C17 ranking/preview leaf.

NeuroForge gives the global builder a reusable library of **456 individually exported Reaper functions**, organized as **24 subsystems × 19 functions**. Every operation has a stable `NFX-001`–`NFX-456` identifier, a descriptive callable name, a family, and an effect class.

> The first version is an explainable deterministic planner, not a trained neural network. No remote model is called. A future model adapter remains disabled until privacy, provenance, capability and resource contracts exist.

## Subsystems

| # | Family | IDs | Responsibility |
|---:|---|---|---|
| 1 | `project-sensing` | 001–019 | Workspace structure, project profile, entry points, change surface |
| 2 | `intent-reasoning` | 020–038 | Goals, constraints, ambiguity, acceptance criteria |
| 3 | `architecture-synthesis` | 039–057 | Architecture candidates, layers, boundaries, interfaces |
| 4 | `component-intelligence` | 058–076 | Reuse, compatibility, licenses, provenance, adapters |
| 5 | `dependency-intelligence` | 077–095 | Dependency graphs, conflicts, versions, impact and risk |
| 6 | `ui-composition` | 096–114 | Screens, layout, navigation, states, responsiveness |
| 7 | `design-system-cognition` | 115–133 | Tokens, contrast, typography, spacing, themes |
| 8 | `data-modeling` | 134–152 | Entities, schemas, migrations, validation and lineage |
| 9 | `api-contracts` | 153–171 | API surfaces, versioning, errors, compatibility |
| 10 | `code-synthesis` | 172–190 | Scaffolds, refactoring plans, code review and simplification |
| 11 | `asset-resource-forge` | 191–209 | Asset manifests, resource budgets, fonts, icons and packaging |
| 12 | `build-orchestration` | 210–228 | Targets, build graph, presets, toolchain and reproducibility |
| 13 | `incremental-compilation` | 229–247 | Change impact, cache keys, invalidation and partial rebuilds |
| 14 | `diagnostics-repair` | 248–266 | Error classification, root-cause hints and repair plans |
| 15 | `test-intelligence` | 267–285 | Coverage gaps, boundary cases, regression and fixture plans |
| 16 | `formal-verification` | 286–304 | Invariants, effects, bounds, ABI and deterministic evidence |
| 17 | `performance-intelligence` | 305–323 | Hot paths, memory, latency, vectorization and benchmarks |
| 18 | `resource-concurrency` | 324–342 | Resource bounds, lifetimes, locks, queues and races |
| 19 | `accessibility-localization` | 343–361 | Keyboard, focus, contrast, localization and text expansion |
| 20 | `security-governance` | 362–380 | Trust boundaries, capabilities, secrets and supply-chain checks |
| 21 | `release-engineering` | 381–399 | Packages, checksums, SBOM, smoke tests and rollback |
| 22 | `workspace-automation` | 400–418 | Snapshots, branch checks, patch previews and task queues |
| 23 | `provenance-collaboration` | 419–437 | Source trace, review handoff, decisions and audit trails |
| 24 | `adaptive-learning-recovery` | 438–456 | Reviewed feedback, drift checks, checkpoints and recovery |

## Reaper API

Import `modules/global_builder_neuro/functions.v1.rpr`; each `neuro_*` export is callable directly. The module also exposes:

- `neuro_catalog()` and `neuro_families()`
- `neuro_find(identifier)` and `neuro_catalog_by_family(family_id)`
- `neuro_catalog_validate()`
- `neuro_prepare(identifier, request)`

Each call returns a versioned envelope:

`[schema, stable_id, function_name, effect_class, mode, request_payload, host_commit_policy]`

Unknown identifiers fail closed. `applications/global_native_builder_neuro/checks.rpr` is the Reaper conformance entry point.

## Native C17 API

`include/reaper/global_builder_neuro.h` declares bounded lookup, catalog access, validation, deterministic token ranking and immutable preview preparation. The leaf library limits queries to 1,024 bytes, payloads to 4,096 bytes and ranked results to 64 matches. It uses no heap allocation and has no filesystem, network, process, privilege or hardware effects.

## Effect and commit policy

| Effect | Meaning |
|---|---|
| `read-only` | Inspection / analysis; a host adapter must still grant read access. |
| `plan-only` | A proposal or transformation plan; no mutation occurs in this module. |
| `workspace-preview` | A proposed workspace change; requires revision checks, rollback evidence and explicit host approval. |

All 456 Reaper functions return `preview-only`. The native API sets `confirmation_required` for workspace-preview operations. That flag is a safety hint, **not authorization**. No source writes, package installs, releases or main-branch merges occur here.

## Files and verification

- Canonical operation catalog: `modules/global_builder_neuro/catalog.v1.json`
- Generated Reaper API: `modules/global_builder_neuro/functions.v1.rpr`
- Generator: `tools/generate_global_builder_neuro.py`
- Native leaf: `src/global_builder_neuro.c` + `src/global_builder_neuro_registry.inc`
- Application facade: `applications/global_native_builder_neuro/`
- Regression coverage: `tests/test_global_builder_neuro.c` and Python generator / Reaper contract tests

Run:

```sh
python tools/generate_global_builder_neuro.py --check
cmake --build build --target reaper_global_builder_neuro reaper-global-builder-neuro-tests
ctest --test-dir build -R native-global-builder-neuroforge --output-on-failure
python -m reaper applications/global_native_builder_neuro/checks.rpr
```

## Integration boundary

The callable library, catalog, deterministic ranker and preview API are implemented. A trusted native builder host adapter is still required to turn previews into concrete builder operations, bind project-specific tools and enforce capabilities/revisions. Reaper Studio GUI wiring and end-to-end host evidence are not claimed complete.
