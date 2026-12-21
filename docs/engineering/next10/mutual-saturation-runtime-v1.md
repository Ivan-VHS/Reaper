# NEXT-10 — Mutual Saturation Runtime v1

**Repository:** Ivan-VHS/Reaper  
**Branch:** `feat/mutual-saturation-protocol-v1`  
**Outcome:** Turn the supplied mutual-enrichment idea into an explicit, verifiable repository/language contract that reuses VHS Language Fabric.

## Horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / confidence | Status |
|---:|---|---|---|---|
| 1 | Inspect the two supplied designs and current repository inventory | Compare proposed extractor/runtime against live Fabric, profiles, build and tests | Existing facilities may overlap; High | Verified |
| 2 | Fix architecture and safety boundary | Reuse typed registry; preserve repository ownership; deny unverified execution | Avoid duplicate registry and unsafe dynamic loading; High | Verified |
| 3 | Add C17 saturation export/import API | Explicit descriptor, ABI, maturity, transport, effects and pinned provenance; bounded storage | Public ABI must remain additive; High | Implemented |
| 4 | Add native conformance fixture | Positive invocation plus duplicate, provenance, ABI, identity, maturity, permission and sealing cases | Compile warnings and linkage must be resolved; Medium | Implemented, not yet executed |
| 5 | Wire CMake target and test | Build the existing typed registry as a target and register `native-mutual-saturation-v1` | Root CMake target was referenced by tests but not declared; Medium | Implemented, CI pending |
| 6 | Publish ten-repository adoption matrix and schema | Mirror canonical adoption and federation data; add Kungen only as documentation-only | Keep statuses and domain ownership exact; High | Implemented |
| 7 | Add manifest regression tests and task traceability | Assert all repository IDs and interface edges match canonical sources | Avoid brittle status duplication; High | Implemented, not yet executed |
| 8 | Run targeted C17 build and conformance checks in CI | Confirm compiler diagnostics, test pass and CMake install integration | Requires workflow run evidence; Medium | Predicted |
| 9 | Review and harden the public contract | Inspect complete diff, correct failed gates, ensure no unverified edge is executable | Requires fresh CI and peer API review; Medium | Predicted |
| 10 | Open reviewable PR and refresh adoption backlog | PR contains commits, changed paths, CI evidence and explicit next adapters | Do not merge main or claim all peers are integrated; High | Predicted |

## Known / Inferred / Unknown

**Known**
- VHS Language Fabric, language federation, typed registry, module-call schema and repository adoption profiles already exist.
- Reaper is the coordinator for language semantics and general orchestration; Pytyliki owns bounded native mechanisms.
- The existing typed operation registry has fixed caller-owned storage, typed signatures, ABI versioning and capability checks.
- Existing repository interfaces carry distinct implemented, partial, specified-only, planned, bootstrap and not-applicable states.

**Inferred**
- An explicit export/import binder is the smallest useful runtime primitive to turn existing typed operation registrations into controlled cross-repository imports.
- Repository-specific adapters can later publish descriptors without moving domain-owned implementations.

**Unknown**
- Whether all existing CMake targets and tests build cleanly in the current CI environment.
- Which peer repositories already expose a fully tested operation that can satisfy the new `verified` maturity gate.
- Whether any current adapter can provide manifest digests and exact source revision evidence at registration time.

## Execution record

- Inspected all ten owner repositories and the current Fabric authority.
- Added the C17 contract binder, native tests, CMake wiring, central adoption registry/schema, Python manifest regression tests and this forecast.
- No local checkout is available through the connected GitHub interface; compile/test outcomes must be read from the branch's CI run after reviewable PR creation.
