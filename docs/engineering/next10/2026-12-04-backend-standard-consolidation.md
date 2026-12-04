# NEXT-10 — Reaper backend standard consolidation

**Repository:** Ivan-VHS/Reaper
**Branch:** feat/backend-contract-consolidation-2026-12-04
**Status:** In progress — duplicate generic backend standard replaced by a Reaper-specific entry point on the working branch.

## Known / Inferred / Unknown

### Known
- The local backend standard was byte-identical to DAK's shared generic standard, creating a second copy of common requirements.
- Reaper already has `.architecture/backend-engineering.v1.json`, a backend foundations registry, a backend federation registry and accepted compiler-stage ADRs.
- The reference runtime, VM, local HTTP backend, SQLite store and experimental C17 Typed IR emitter have separate modules and focused tests.
- The current C17 Typed IR source emitter verifies a narrow `i64`/`u32`, single-function/single-block subset and delegates machine-code generation to the host compiler.

### Inferred
- A local scope document plus canonical shared link reduces drift while preserving Reaper-only compiler/runtime requirements.
- Backend implementation changes should continue as isolated vertical slices backed by the existing conformance and backend test suites.

### Unknown
- Required GitHub Actions results for this branch are not yet available.
- No full native compiler build or cross-platform parity claim is made by this documentation change.

## Ten-stage rolling forecast

| # | Outcome | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect current backend source, test and architecture ownership | Current modules, test entry points, ADRs and profile inspected | Avoid basing changes on stale copied docs | High | Verified — 2026-12-04 |
| 2 | Confirm canonical common standard owner in DAK | Reaper and VentuSample links resolve to DAK canonical path | Repositories retain their own project constraints | High | Verified — 2026-12-04 |
| 3 | Replace duplicated document with Reaper-specific architecture entry point | Entry point preserves scope, current C17 limits, backend-server boundary and authoritative links | Avoid implying full native parity or hosted deployment | High | In progress — committed on branch |
| 4 | Keep backend profile and foundation registry as implementation evidence | Registry and profile remain unchanged unless code evidence changes | Avoid maturity inflation | High | Ready |
| 5 | Run reference runtime, VM and local backend tests | Focused tests pass on this branch revision | Some platform-specific tests may be unavailable locally | High | Predicted |
| 6 | Run Typed IR C17 workflow when native sources or fixture paths are touched | Golden source and executable fixture pass; unsupported cases fail closed | This documentation slice should not change native code | High | Predicted |
| 7 | Run backend profile/federation CI | Workflow validates profile, schema, graph and evidence paths | Remote Actions result is required | Medium | Predicted |
| 8 | Review DAK cross-repository contracts and local profile references | Links, status terms and contract ownership remain consistent | DAK branch may change before merge | Medium | Predicted |
| 9 | Review diff and open a focused PR | One scoped docs change, no production runtime or ABI change | Protected branch/check requirements | High | Predicted |
| 10 | Merge only after required checks and refresh native backend forecast | CI evidence recorded; next backend implementation slice identified from source gaps | Do not infer native backend readiness from docs | High | Predicted |

## Current branch evidence

- `docs/BACKEND_ENGINEERING_STANDARD.md` now delegates common rules to DAK v1.1 and records Reaper-specific ownership/limits.
- No Reaper runtime, grammar, IR, ABI, native code or backend profile was changed.
