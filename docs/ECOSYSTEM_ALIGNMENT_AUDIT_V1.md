# Ecosystem alignment audit v1

**Date:** 2026-12-18  
**Source branch:** `chore/ecosystem-reaper-alignment-v1`  
**Portfolio authority:** [Ecosystem Repository Integration v1](ECOSYSTEM_REPOSITORY_INTEGRATION_V1.md)  
**Code baseline:** [Ivan-VHS Code Style v1.1](IVAN_VHS_CODE_STYLE.md)

## Audit scope

This first pass inspected the recursive Git trees of all ten connected repositories, their root engineering agreements, repository-specific code-style documents, Reaper integration manifests and representative architecture/CI contracts. It establishes ownership, language surfaces, current Reaper relationship maturity and a common code-standard entry point.

This is a **topology and contract audit**, not a claim that every source file has been line-by-line reviewed or reformatted. The source trees contain approximately 10,846 tracked paths across the ten repositories. A full source modernization must be split into module-sized changes with before/after native test evidence.

## Repository inventory

The counts below are the paths returned by each repository's recursive Git tree on `main` during this audit. `.rpr` counts include source-level contracts, examples, tests and workflow marker files; they do not imply runtime execution.

| Repository | Tracked paths observed | `.rpr` files | Reaper relationship | Finding |
|---|---:|---:|---|---|
| Reaper | 2,856 | 766 | Canonical owner | Owns Reaper semantics, compiler policy, shared contracts and orchestration. |
| Pytyliki | 1,362 | 27 | Backend federation / tested path | Native provider; current C11 core and explicit C ABI/DABI64 adapters remain evidence-gated. |
| OPlague | 816 | 12 | Backend federation / tested path | OPL and OPLAG remain distinct; read-only device/package evidence and guarded local transactions. |
| VentuSample | 793 | 10 | Backend federation / tested path | Audio-domain owner; existing C++20 DSP/offline render path remains authoritative. |
| DAK | 3,338 | 235 | Backend federation / tested path | Duck OS service/IPC/VFS/storage consumer; privileged mechanisms remain capability-gated. |
| Kaskad | 705 | 13 | Optional research support | Mathematics-first; optional relationship is not an enabled runtime dependency. |
| Ynifed | 293 | 28 | Source contracts only | Reaper owns general policy; Ynifed owns decision archive and bounded YNI manifest semantics. |
| MEMENTO | 189 | 10 | Source contracts only | Reaper source-level RIFT policies coexist with the C/C++/Qt application; no runtime dependency claimed. |
| SAM | 232 | 19 | CI policy conformance | Reaper policy is checked/executed in CI; SAM uses a machine-readable merge contract in its production flow. |
| Kungen | 262 | 1 | Documentation governance only | A handbook; its Reaper file is a layout-check source marker, not an executable integration. |

The existing [Reaper Backend Federation v1](REAPER_BACKEND_FEDERATION_V1.md) remains a six-repository backend federation. The wider portfolio registry deliberately does not promote Ynifed, MEMENTO, SAM or Kungen into backend-service members.

## Code-standard baseline before this change

- Reaper already owned `docs/IVAN_VHS_CODE_STYLE.md` v1.1 and a Reaper-specific `AGENTS.md`.
- Pytyliki, OPlague and VentuSample had local human-readable code standards and EditorConfig/formatter conventions.
- DAK had its Psychoporter code-style profile and native analysis/formatting configuration.
- Kaskad had its own structural/factual engineering standard, with a prohibition on adding mandatory third-language validation/runtime tooling.
- Ynifed and MEMENTO had detailed local engineering agreements.
- SAM and Kungen did not have a root `AGENTS.md` engineering entry point at the time of inspection.
- EditorConfig existed in Reaper, Pytyliki, OPlague, VentuSample, DAK and Kaskad; it was missing in Ynifed, MEMENTO, SAM and Kungen.

## Changes prepared in this alignment pass

1. Added a portfolio-wide registry and JSON Schema in Reaper, separate from the existing six-member backend federation.
2. Added Reaper-native registry validation source and a least-privilege GitHub Actions workflow.
3. Added a common integration-profile schema and local Reaper relationship profiles/boundary documents for Ynifed, MEMENTO, SAM and Kungen.
4. Added the shared code-standard pointer to all ten root engineering agreements; created new agreements for SAM and Kungen.
5. Added missing EditorConfig files to Ynifed, MEMENTO, SAM and Kungen; added explicit four-space Reaper-source indentation to existing EditorConfig files that did not declare it.
6. Preserved each repository's existing language, ABI, domain ownership, test system and safety rules. No source files were mass-renamed or bulk-formatted.

## Remaining modernization work

The next source-review passes should be performed in this order:

1. **Reaper:** validate the new registry using the pinned reference runtime; then audit public language/compiler/runtime contracts, diagnostic stability and cross-repository adapter parity.
2. **Native boundary:** review Pytyliki C11 mechanisms and DAK's DABI64/IPC contracts together, checking ABI layout, ownership, bounds, cancellation, resource ceilings and native test evidence.
3. **Domain adapters:** review OPlague transaction/read-only guarantees and VentuSample's DSP/render/preset transactions without weakening their product-specific constraints.
4. **Source-contract consumers:** review Ynifed and MEMENTO Reaper source contracts against actual runtime maturity; keep them source-only until their runtime evidence is real.
5. **Conformance and research:** review SAM's merge-gate conformance corpus and actuator idempotency; keep Kaskad math/proof ownership independent from software integration.
6. **Handbook/tooling:** review Kungen's documentation build, source provenance and safety checks without adding a programming-language or runtime dependency.

Each pass must capture a baseline, change a narrow module, run the same native tests after the change, add regression/boundary cases, inspect the full diff and state exactly what was not executed. Formatting is separate from behavior changes.

## Pull-request status

The alignment changes are open as draft pull requests. The current source branch is ahead of `main` in all ten repositories and no branch is behind at the time of this snapshot. GitHub Actions checks were observed as queued or pending during this pass; no build/test pass is claimed until the checks complete.


## Current repository access reconciliation — 2026-12-25

The 2026-12-18 inventory above is retained as a historical snapshot. A subsequent GitHub API observation on 2026-12-25 resolved eight of the ten registered repositories: Reaper, Pytyliki, DAK, OPlague, VentuSample, Kaskad, SAM and Kungen. Requests for Ynifed and MEMENTO returned HTTP 404. This does not establish deletion; privacy, rename, access permissions or unresolved repository visibility remain possible explanations.

The portfolio registry and Reaper-native catalogue retain both references with access state `unavailable`. SAM's fleet automation allow-list disables those two entries pending a successful access recheck. Their source-contract relationship labels are not upgraded or downgraded solely because the API lookup was unavailable.
