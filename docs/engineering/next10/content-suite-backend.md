# NEXT-10 — Offline Content Suite backend

**Task:** define and implement five complete offline-first replacement applications on the Reaper backend.  
**Branch:** feat/offline-content-suite-backend-v1  
**Status:** stage 1 in progress at plan creation.

## Known / Inferred / Unknown

### Known
- Reaper owns language semantics, typed contracts, effects, capability admission, backend selection and diagnostics.
- The current Reaper local service checks Reaper source and optionally executes a restricted program; it is not a content application API.
- The source list spans publishing/typography, raster/vector/3D, audio, video/animation/VFX, developer tooling, offline knowledge and system utilities.
- Reaper's non-audio scope assigns creative audio production and DSP to VentuSample.
- The repository's project federation matrix and backend federation documents disagree about whether a VentuSample runtime adapter exists.
- Current DAK application foundations are a separate six-product suite and are not repurposed by this task.

### Inferred
- The broad source list is best grouped into five independent apps: publish, visual, audio, motion and foundry.
- Shared project, asset, format, job, plugin, snapshot and diagnostic contracts can reduce duplicated implementation while keeping engines and product domains separate.
- The first safe deliverable is a machine-checkable product boundary and source-tool inventory, not fabricated media or document processing.

### Unknown
- Which platform engines/codecs are acceptable for each format and whether their licenses permit the intended redistribution.
- The actual formats, fidelity thresholds and user workflows required for a claim of parity with each listed application.
- Which repository will own the Motion processing engines.
- The authoritative VentuSample/Reaper integration transport until the conflicting federation documents are reconciled.
- The target platform matrix and minimum hardware/resource budgets for full render/3D/RAW/DAW workloads.

## Ten-stage rolling forecast

| # | Outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Reaper-native catalog for five apps, exact source-tool inventory, versioned contract and dual-engine fixture | First stage; tree-walk and VM print the exact PASS marker; malformed and duplicate records reject | Syntax/runtime mismatch; repair fixture before claiming success | High | In progress |
| 2 | Feature-level parity matrix and format/workflow acceptance corpus | Stage 1; every source application's described capability maps to a testable feature ID | Missing source details; mark unknown rather than invent compatibility | High | Ready |
| 3 | Shared project, asset, operation, job and snapshot contracts | Stage 2; schemas validate positive/negative/boundary fixtures and generations | Cross-domain coupling; keep metadata contracts separate from engines | Medium | Predicted |
| 4 | Local durable store and safe import/export boundary | Stage 3; migration, atomic write, backup, path confinement and corruption tests | Platform filesystem differences; implement through explicit host adapter | Medium | Predicted |
| 5 | Publish backend vertical slice | Stage 4; round-trip document/font sample corpus and deterministic pagination/export tests | Fonts/layout/CMYK fidelity; limit advertised formats until validated | Low | Predicted |
| 6 | Visual backend vertical slice | Stage 4; image/vector/RAW/3D/CAD fixtures with bounded, measurable output | Heavy native engines and licenses; adapter qualification before integration | Low | Predicted |
| 7 | Audio ownership and engine integration | Stage 2; reconcile federation matrix, then qualify VentuSample handoff and DSP behavior | Existing source conflict; block live integration until resolved | Medium | Blocked pending contract reconciliation |
| 8 | Motion editor and processing pipeline | Stage 3; sample timeline, proxy, codec, VFX and animation acceptance corpus | No established owner; maintain explicit unavailable state until an engine is chosen | Low | Predicted |
| 9 | Foundry workflows and secure OS adapters | Stages 3–4; local IDE/toolchain, knowledge, containers, archives and vault tests | Privileged operations; capability-deny-by-default and no shell fallback | Medium | Predicted |
| 10 | Cross-app hardening and parity release gate | Stages 5–9; CI matrix, offline soak, fuzzing, performance, security, accessibility and reproducible build evidence | Scope too broad for single release; ship per-app maturity and block unsupported parity claims | High | Predicted |

## Stage-1 evidence to record

- Current base: Reaper main branch tree inspected before edits.
- Existing local backend and federation contracts inspected.
- Contract source: domains/content_suite/contract.rpr.
- Conformance fixture: domains/content_suite/conformance.rpr.
- CI result and commit SHA: fill only after the branch run is observed.
