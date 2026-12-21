# Reaper Improvement Modules — Implementation Plan v1

**Reviewed:** 2026-12-21  
**Status:** Source and targeted tests committed on the implementation branch; full CI and release qualification pending  
**Repository baseline:** `main`  
**Scope:** the five Reaper proposals `RPR-01` through `RPR-05`

This document is the audit and acceptance specification for the five imported Reaper improvements. The implementation branch now contains the corresponding Python modules, runtime/DAP hooks, registry, CLI surfaces and focused tests. A source commit is not a release claim: full CI, make verify-all, native parity and release qualification remain separate gates. Production changes must follow the evidence-first improvement review and the status rules in docs/IMPLEMENTATION_ROADMAP.md.

## Implementation snapshot — 2026-12-21

| Module | Current branch implementation | Verification boundary |
|---|---|---|
| M01 — Backend Conformance Gate | Versioned feature × backend registry, AST feature extraction, strict compatibility decision, optional evidence-path validation and CLI | Python reference claims are evidence-linked. Native C17/VOLT//15 partial or unsupported states fail closed in strict mode. |
| M02 — Diagnostic Contract | Family-aware code validation, severity/stage/span validation, duplicate/retired-ID checks and active-catalogue audit helper | Existing stable namespaced identifiers are preserved. |
| M03 — Pure Effect Policy | Existing platform effect inference plus direct builtin contracts, strict unknown/dynamic-call rejection and import-effect summary gate | Unresolved imports and dynamic host calls are rejected. This is static policy, not a host sandbox. |
| M04 — Profile Converter | Token-span renderer, preferred .ka aliases, target parse and canonical AST fingerprint verification; CLI refuses overwrite by default | Exact keyword tokens change; comments, strings and non-keyword text are preserved. |
| M05 — Pipeline Trace / DAP | Optional interpreter observer around the already-executed :: stage, bounded redacting buffer and read-only DAP request | Instrumented Python tree-walk path only. VM/native event parity is not claimed. |
| M06 — CI and release gate | Focused contract workflow runs targeted suites and the existing make verify-all gate | Workflow must pass before any status is promoted to release-qualified. |

The branch implementation is not a merged release. The targeted local module tests passed during preparation; one full-frontend conversion test is intended to run in the repository CI environment. The full repository test suite has not been run in this environment.

## 1. Audit and deduplication decisions

| Epic | Current repository evidence | Finding | Decision |
|---|---|---|---|
| RPR-01 — Backend Conformance Gate | `docs/FEATURES.md`, `docs/COMPILER_PIPELINE_V1.md`, `conformance/manifest.v1.json`, backend tests and CI workflows | Conformance fixtures and backend checks already exist, but feature status is not yet one authoritative, evidence-backed matrix consumed by every target adapter. | Extend the existing corpus and CI. Add a versioned feature × backend capability source; do not create a second test runner. |
| RPR-02 — Diagnostic Contract | `reaper/diagnostics.py`, `reaper/diagnostic_catalog.py`, `docs/errors/DIAGNOSTICS.md` | Stable structured diagnostics and a shared catalog already exist. | Harden validation, uniqueness, source-span projection and adapter parity. Preserve namespaced IDs. |
| RPR-03 — Pure Effect Policy | `reaper/effects.py`, `reaper/typecheck.py`, `reaper/platform_v2/effects.py`, `reaper/dynamic_calls.py` | Effect context and call-graph analysis exist, but vocabularies and builtin declarations are split across layers. Strict unknown-call policy needs to be explicit. | Consolidate the vocabulary and inference contract. Add a pure-only policy over the existing analysis; do not create a parallel effect engine. |
| RPR-04 — `.rpr` ↔ `.ka` Converter | `reaper/syntax_profiles.py`, `reaper/lexer.py`, `docs/KA_UKRAINIAN_CODING_PROFILE_V1.md`, `tests/test_syntax_profiles.py` | Exact alias profiles already feed the shared canonical language pipeline. A safe source-preserving bidirectional converter is still a distinct capability. | Add a token-span renderer and round-trip semantic check. Never use global text replacement or a second parser. |
| RPR-05 — Pipeline Trace in DAP | `reaper/dap.py`, `reaper/debugger.py`, `reaper/runtime.py`, `docs/FEATURES.md` | Statement-level debugging exists. Execution Trace has a native API, while full frontend/VM/backend event hooks are still incomplete. | Extend the existing debugger with opt-in, bounded `::` stage observations. Do not create a second debugger or evaluate a stage twice. |

### Diagnostic identifier compatibility

The original spreadsheet proposed `^RPR-[0-9]{4}$`. That rule is incompatible with identifiers already in use, including `RPR-E…`, `RPR-R…`, `RPR-EFF…`, `RPR-O…` and type-related families. The implementation must validate the established family grammar and uniqueness; it must not renumber or retire existing identifiers as a side effect.

## 2. Module architecture

### M01 — Backend Conformance Gate
**Parent:** RPR-01  
**Primary deliverables:** `reaper/backend_capabilities.v1.json`, `reaper/conformance_gate.py`, `tests/test_conformance_gate.py`.

Responsibilities:
- Define stable feature IDs and a versioned record for feature, target, maturity state, evidence and known exclusions.
- Keep Python reference, native C17 and VOLT//15 target claims separate.
- Normalize `.ka` syntax to canonical feature IDs before comparison.
- Extract required features from the canonical frontend representation and reject unsupported lowering before code generation.
- Carry source spans into compatibility diagnostics.
- Expose a deterministic machine-readable report for CLI, Studio and CI.

Acceptance:
- Every `implemented` claim links to an executable test, conformance fixture or required CI check.
- Parser acceptance never implies backend execution support.
- Unknown feature or target state fails closed.
- Positive and negative fixtures cover every target profile.

### M02 — Diagnostic Contract
**Parent:** RPR-02  
**Primary deliverables:** `reaper/diagnostic_contract.py`, `tests/test_diagnostic_contract.py`; hardening of the existing diagnostic modules.

Responsibilities:
- Validate code-family syntax, catalogue field shape, severity, stage and message.
- Detect duplicate IDs across the canonical catalogue and adapter projections.
- Keep source byte spans separate from LSP/editor coordinate projections.
- Verify CLI, LSP and DAP preserve the same code, severity, stage and source identity.
- Reserve retired IDs permanently and validate quick-fix edit contracts.

Acceptance:
- Existing namespaced diagnostic IDs remain stable.
- Unicode and CRLF fixtures prove the correct coordinate mapping.
- A duplicate ID, malformed record or incompatible adapter payload fails CI.
- Localized messages do not alter machine identifiers.

### M03 — Pure Effect Policy
**Parent:** RPR-03  
**Primary deliverables:** `reaper/effect_registry.v1.json`, `reaper/pure_policy.py`, `tests/test_pure_policy.py`; consolidation of the current effect maps.

Responsibilities:
- Establish one versioned effect vocabulary and compatibility aliases.
- Reconcile builtin effect declarations across `effects.py`, `typecheck.py` and `platform_v2/effects.py`.
- Preserve direct and transitive call-graph inference; cover callbacks, `::` pipelines, resolved imports and registered dynamic calls.
- Provide a strict pure-only preset and explain the effect origin for each denial.
- Treat unresolved host calls as unknown in strict mode.
- Keep declared effects separate from host capability grants.

Acceptance:
- Every builtin has one canonical direct-effect contract.
- Recursive call graphs converge deterministically.
- Pure mode rejects known and unresolved host effects.
- Tests prove that source declarations alone cannot grant filesystem, network, process, device or native access.

### M04 — Profile Converter
**Parent:** RPR-04  
**Primary deliverables:** `reaper/profile_converter.py`, `reaper/profile_converter_cli.py`, `tests/test_profile_converter.py`.

Responsibilities:
- Render canonical keyword tokens using a deterministic preferred `.ka` spelling.
- Convert in both directions using lexer token spans and existing alias tables.
- Preserve comments, string literals, identifiers, escapes, line endings and untouched trivia.
- Parse the output with the destination profile before writing.
- Compare a location-independent canonical AST fingerprint before accepting a round trip.
- Offer preview/diff mode and refuse destructive overwrite by default.

Acceptance:
- Equivalent `.rpr` and `.ka` programs produce the same canonical AST fingerprint.
- Only recognized keyword-token ranges are changed.
- Negative parse and round-trip tests prove that failed conversion does not overwrite the source.
- No heuristic inflection, transliteration or broad substring replacement is introduced.

### M05 — Pipeline Trace for DAP
**Parent:** RPR-05  
**Primary deliverables:** `reaper/pipeline_trace.py`, `tests/test_pipeline_trace.py`; hooks in the existing runtime, debugger and DAP adapter.

Responsibilities:
- Give each `::` stage a stable source-linked identity.
- Capture before/after previews during the existing evaluation, without re-running the stage.
- Use a per-session bounded ring buffer with limits on event count, depth, item count and serialized bytes.
- Redact marked secrets before storage and before protocol output.
- Correlate events with source spans, call frames and a session operation ID.
- Add a read-only DAP custom request and a Studio stage-tree projection.
- Dispose trace state on terminate, disconnect, cancellation and execution failure.

Acceptance:
- Capture is opt-in and disabled by default.
- Trace memory and payload size remain bounded under adversarial inputs.
- Redaction happens before values enter the trace buffer.
- Ordinary statement stepping remains unchanged when pipeline tracing is disabled.
- Benchmarks report measured overhead; no synthetic latency claim is permitted.

### M06 — Cross-module CI and release gate
**Parents:** RPR-01 through RPR-05  
**Primary deliverables:** `tests/test_reaper_improvement_contracts.py`, `.github/workflows/reaper-improvements.yml`, updates to `docs/FEATURES.md`.

Responsibilities:
- Validate capability schemas and evidence references.
- Run diagnostic registry and adapter-parity tests.
- Run effect-registry and pure-policy positive/negative fixtures.
- Run `.rpr`/`.ka` conversion and semantic round-trip tests.
- Run trace bounds, redaction, disposal and overhead qualification.
- Keep roadmap maturity claims synchronized with tested behavior.

Acceptance:
- The normal `make verify-all` path remains authoritative.
- New CI checks are additive and do not bypass existing required checks.
- A feature moves to implemented only with source, tests and required CI evidence.

## 3. Implementation order

| Wave | Focus | Modules | Exit gate |
|---|---|---|---|
| W1 — Foundation | Canonical IDs, schemas, diagnostic family rules, effect vocabulary, trace event envelope | M01, M02, M03, M04, M05 | Versioned contracts validate and have no duplicate sources of truth. |
| W2 — Contracts | Feature extraction, span projection, call-graph contracts, AST fingerprint, trace IDs | M01–M05 | Deterministic positive/negative unit tests pass. |
| W3 — Pipelines | Backend gate, profile conversion, callback/import propagation, DAP stage hooks | M01, M03, M04, M05 | End-to-end fixtures show the correct source-to-target behavior. |
| W4 — Effects | Pure-only preset and policy explanations | M03 | Known non-pure and unknown host effects are rejected. |
| W5 — Security | Fail-closed host access, bounded trace values, redaction and cleanup | M03, M05 | Security and resource-boundary tests pass. |
| W6 — Scale | CLI/Studio projections, CI drift checks, localization and benchmarks | M01, M02, M04, M05, M06 | Evidence-backed status report and release gate are green. |

## 4. Shared engineering rules

1. Extend the existing module that owns a behavior; do not create a competing registry, parser, debugger or test runner.
2. Unknown support is not support. Unknown effects are not pure. Unverified backend features remain partial or unsupported.
3. A source-level effect declaration describes requirements; only the runtime host can grant capabilities.
4. All generated or transformed source is parsed and checked before it can replace an existing file.
5. Debug tracing is observational, bounded, opt-in and privacy-safe.
6. Performance statements require a reproducible workload and measured baseline.
7. This plan does not claim a full native compiler, general VOLT//15 backend, OS-level sandbox or complete pipeline debugger.

## 5. Proposal and verification workflow

Implementation patches should be submitted through the existing evidence-first proposal contract:
- `reaper/improvement_review.py`
- `schemas/improvement-proposal.v1.schema.json`
- `docs/IMPLEMENTATION_ROADMAP.md`

Each production patch should identify the exact files, source evidence, compatibility impact, explicit effects, negative and boundary tests, verification backends and rollback path. This document does not replace that review gate.
