# NEXT-10 — Reaper 2027 Language Quality Standard

**Task:** Establish and adopt the 300-trait 2027 quality target across Reaper-owned language surfaces.  
**Primary workstream:** Language Engineering.  
**Baseline:** `8cd83ced6f7f27aa7ddeff211c85e640c01871ff` (`2026-12-19`).  
**Known:** Reaper has a Python reference runtime, tree-walk/VM compatibility surfaces, a bounded C17/native compiler path, typed IR, CLI, Studio, LSP/DAP, a conformance seed corpus and many subsystem-specific contracts.  
**Inferred:** The main risk is false maturity across independently evolving runtime/backend/tooling surfaces, not a lack of design vocabulary.  
**Unknown:** Fresh end-to-end parity and performance evidence for every declared target; current GPU/NPU, hard real-time, cluster and memory ownership guarantees.

| # | Stage / outcome | Dependency and acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Confirm repository authority, workstream and current architecture | Read AGENTS, local VHS maps, feature matrix, semantic core, CI and recent main commit | Repo identity mismatch; resolved to Ivan-VHS/Reaper | High | Verified |
| 2 | Normalize all 300 traits into six engineering gates | Exactly six coherent domains, 50 traits each; no trait becomes a marketing claim | Ambiguous absolute adjectives; reinterpret as measurable objectives | High | Verified |
| 3 | Add versioned machine-readable registry and JSON Schema | 300 unique IDs; gate/maturity relation valid; schema fixes counts and enums | Registry may drift from docs; keep docs generated/derived from registry | High | Verified |
| 4 | Add a CI integrity check for counts, IDs, gates and evidence paths | Workflow fails on duplicates, missing categories, broken evidence paths or unsupported status | Runner/environment differences; use Node built-ins only | High | Ready (CI pending) |
| 5 | Publish normative 2027 engineering standard | Explicit scope, gate criteria, ownership, maturity states and non-promises | Avoid duplicating existing standards; link authoritative source docs | High | Verified |
| 6 | Connect the standard from primary entry points | README and feature index point to one source of truth | Localization drift; update English and Russian entry points together | High | Verified |
| 7 | Run registry, schema-shape and path-integrity checks | 300 IDs, six groups of 50, allowed states, linked gates and all evidence paths checked in branch contents | GitHub connector cannot run shell locally; Actions must execute the same gate | Medium | Verified (structural inspection) |
| 8 | Run targeted language baseline checks | Existing conformance, compiler, formatter, diagnostics and budget checks remain green | Large existing CI fan-out may queue/cancel; report only observed runs | Medium | Predicted |
| 9 | Review claims against Feature Matrix and Semantic Core | No contradiction with documented partial native/type/conformance boundaries | Hidden subsystem contracts; leave unclear items partial/planned | High | Predicted |
| 10 | Open reviewable PR and publish residual gaps/next horizon | Diff reviewed, CI status read, no direct main changes | Required checks may still be queued; leave PR open | High | Predicted |

## Execution notes

- Preserve `main`; all changes are on `feat/reaper-2027-quality-standard`.
- This first slice is documentation, schema, static registry and CI configuration; it does not change runtime semantics or claim that 300 properties are already implemented.
- The 2027 standard does not supersede Semantic Core, backend contracts, security policy or VHS ownership maps.
- Update this forecast as evidence arrives. Never mark a stage verified without the exact observed result.


## Verified discovery and validation

- Branch tree was read back after all writes; the registry and schema parse as JSON.
- Observed registry totals: 300 IDs / 300 unique; six categories with 50 each.
- Maturity totals: 204 partial / 88 planned / 8 non-goal / 0 verified.
- Every registry item maps to an existing gate; all gate source/test evidence paths resolve in the branch tree.
- The CI workflow is committed but its GitHub Actions result is still pending; do not call that stage verified until a run completes.
