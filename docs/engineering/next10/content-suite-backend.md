# NEXT-10 — Offline Content Suite backend

**Task:** define and implement five complete offline-first replacement applications on the Reaper backend.  
**Branch:** feat/offline-content-suite-backend-v1  
**Current commit before this forecast update:** 78d807009aa5eb0e6bad8508994ebbfbfb2c557b  
**Status:** application catalog and shared record validators authored; runtime conformance awaits GitHub Actions evidence.

## Known / Inferred / Unknown

### Known
- Reaper owns language semantics, typed contracts, effects, capability admission, backend selection and diagnostics.
- The current Reaper local service checks Reaper source and optionally executes a restricted program; it is not a content application API.
- The source list covers typography/documents, raster/vector/3D, audio, video/animation/VFX, developer tools, offline knowledge and system utilities.
- Reaper's non-audio scope assigns creative audio production and DSP to VentuSample.
- The project federation matrix and backend federation documents disagree about whether a VentuSample runtime adapter exists.
- Current DAK application foundations are a separate suite and are not repurposed by this task.
- The current branch contains a five-application catalog and six shared record validators. The dedicated CI run was queued at the last inspection; no runtime result is yet verified.

### Inferred
- The broad source list maps to five independent products: publish, visual, audio, motion and foundry.
- Shared project, asset, operation, job, plugin, snapshot and diagnostic contracts can reduce duplicated implementation while keeping product engines and domain ownership separate.
- Catalog/record validation is a necessary first increment but is far from full feature parity.

### Unknown
- Which platform engines/codecs are acceptable for each format and whether their licenses permit redistribution.
- Actual formats, fidelity thresholds and user workflows required for parity with each listed application.
- Which repository will own Motion processing engines.
- The authoritative VentuSample/Reaper integration transport until conflicting federation references are reconciled.
- Target platform matrix and minimum hardware/resource budgets for full render/3D/RAW/DAW workloads.

## Ten-stage rolling forecast

| # | Outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Reaper-native catalog for five apps, exact source-tool inventory and v1 schema | Catalog fixture rejects duplicates/unknown apps and passes typecheck + tree-walk + VM; dedicated CI green | Reaper DSL syntax/integration regressions; diagnose CI before advancing maturity | High | In progress — files committed; CI queued at last inspection |
| 2 | Feature-level parity matrix and format/workflow acceptance corpus | Every listed source tool maps each described capability to observable workflows, test fixtures and a supported-format matrix | The source encyclopedia gives high-level feature summaries, not exhaustive specifications; preserve unknowns and define external behavioral test references | High | Ready |
| 3 | Shared project, asset, operation, job, plugin and snapshot contracts | Each record has stable ID/schema, strict shape, bounds, generation rules, exact privileged-effect-to-host-capability mapping and positive/negative/boundary tests on tree-walk and VM | Positional wire drift; keep RPR source, JSON Schema and fixtures synchronized | High | In progress — source/schema/fixtures authored; CI queued at last inspection |
| 4 | Local durable store and safe import/export boundary | Migrations, atomic writes, backup, path confinement, archive limits, hashing, cancellation and corruption recovery are covered by tests | Cross-platform filesystem differences; use explicit DAK/DuckOS capabilities and adapters | Medium | Predicted |
| 5 | Publish backend vertical slice | Document/font project open-edit-save-roundtrip, font table and glyph fixtures, pagination/print export and deterministic conversion tests | Font shaping, layout and print fidelity; limit supported formats until qualified | Low | Predicted |
| 6 | Visual backend vertical slice | Raster/vector/RAW/3D/CAD fixtures compare measurable outputs, color management and deterministic render/geometry results | Heavy native engines and licensing; qualify local adapters before integration | Low | Predicted |
| 7 | Audio ownership and engine integration | Reconcile federation matrix, then qualify VentuSample session/MIDI/DSP/format handoff and verify no audio callback blocking | Existing source conflict; block live adapter until canonical ownership is reconciled | Medium | Blocked — federation documents conflict |
| 8 | Motion editor and processing pipeline | Timeline, proxy, multicamera, codec, VFX and animation fixtures; render/export determinism and recovery tests | No established engine owner; keep adapter unavailable until architecture decision | Low | Predicted |
| 9 | Foundry workflows and secure OS adapters | IDE/language/debug workflows, local web/database/container, offline knowledge/search, spaced repetition, archive and vault tests | Privileged operations; capability-deny-by-default, no ambient shell or secret access | Medium | Predicted |
| 10 | Cross-app hardening and parity release gate | CI matrix, offline soak, fuzzing, performance, security, accessibility, reproducible build and per-feature parity evidence | Too broad for one monolithic release; ship per-app maturity and block unsupported parity claims | High | Predicted |

## Feature coverage baseline

The versioned feature matrix tracks 59 source tools/editions across the five application domains (12 Publish, 10 Visual, 7 Audio, 9 Motion, 21 Foundry). It checks exact catalog target coverage, unique tool names, and non-empty unique feature IDs. The mapped feature descriptions are derived from the supplied encyclopedia's scope and should be expanded into behavioral acceptance tests before engine parity is claimed.

## Current evidence

- Branch: feat/offline-content-suite-backend-v1
- Catalog source: domains/content_suite/contract.rpr
- Catalog fixture: domains/content_suite/conformance.rpr
- Feature matrix: domains/content_suite/feature_matrix.rpr (59 tool/edition records)
- Shared records: domains/content_suite/backend_records.rpr
- Shared record fixture: domains/content_suite/backend_records_conformance.rpr
- Catalog schema: schemas/reaper.content-suite.v1.schema.json
- Feature matrix schema: schemas/reaper.content-suite-feature-matrix.v1.schema.json
- Shared record schema: schemas/reaper.content-suite-records.v1.schema.json
- Focused tests: tests/test_content_suite_contract.py and tests/test_content_suite_records.py
- CI workflow: .github/workflows/content-suite-contract.yml
- Branch commit: fill only after the next integration commit is created.
- CI result: record only after actual jobs complete; a queued workflow is not a pass.

## Latest implementation note

Privileged effect/capability mappings are now enforced for filesystem read/write, process launch, container control, secret access, audio device and GPU compute. The record fixture rejects a filesystem-write operation without host.fs.write. The dedicated workflow's result remains pending until GitHub reports completed check runs.

## Next execution rule

After the current fixtures pass, build the feature-level parity matrix before adding concrete engines. Do not claim complete replacement based on schema/catalog conformance. Keep audio and other unowned engine paths unavailable until their domain contracts and runtime owners are reconciled.
