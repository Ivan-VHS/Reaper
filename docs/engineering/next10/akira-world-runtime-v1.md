# NEXT-10 — Akira World runtime v1

**Task:** Convert the static Akira Story IR into a queryable and verifiable Reaper domain module.  
**Repository:** Ivan-VHS/Reaper  
**Primary stream:** Domain & Integration Engineering  
**Languages:** Reaper domain policy + C17 implementation anchor

## Known / Inferred / Unknown

- **Known:** HARW already provides a strict UTF-8 JSON parser with duplicate-key, depth, node-count and input-size checks. Reaper's core links the HARW value tree.
- **Known:** The current native compiler does not lower arbitrary JSON aggregates or strings into machine code. This task must not claim compiler-backend parity.
- **Inferred:** The existing HARW value tree is the correct in-process substrate for a domain-specific reader; no parallel JSON parser is needed.
- **Unknown:** Whether every current GitHub Actions runner has completed the new C17 test and full repository suite. CI evidence is required before merge.

## Rolling ten-stage forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect repository ownership, HARW parser and CMake test topology | Confirm existing parser API, limits, target graph and task routing | If HARW cannot represent a needed value, stop and extend its contract separately | High | Verified |
| 2 | Freeze the Story IR runtime boundary | Loader accepts only reaper.akira-world-ir/v1; compiler IR and ABI remain unchanged | Avoid accidental promotion of domain JSON into machine IR | High | Verified |
| 3 | Define borrowed-view C API and bounded ownership | Header documents ownership, free semantics, errors and stable IDs | Public layout becomes an API; keep the v1 shape small | High | Verified |
| 4 | Implement strict JSON load and domain semantic verification | Parse, required sections, stable IDs, references, enums, dates, chronological order and causal DAG | Keep validation fail-closed and resource bounded | High | In progress |
| 5 | Add lookup APIs and command-line validation | Character/event lookup by ID; CLI validates the committed world dataset | Keep returned strings borrowed from world lifetime | High | In progress |
| 6 | Add Reaper-native domain policy and conformance fixture | Reference runtime and VM both accept/reject the same pure policy cases | If a construct exceeds current .rpr support, narrow to existing syntax | Medium | In progress |
| 7 | Add C17 positive, negative, malformed and boundary tests | CTest validates valid dataset, duplicate IDs, dangling references, invalid dates, bad schema and malformed JSON | Add cases for each discovered verifier gap | High | In progress |
| 8 | Integrate CMake, install target and verify-all | Clean configure/build/CTest plus Reaper policy tree-walk/VM checks | Existing CMake aggregate linkage may expose target-order or link errors | Medium | In progress |
| 9 | Reconcile docs, maturity matrix and PR evidence | Docs describe actual CLI/API; PR records exact checks and remaining boundaries | Do not claim Typed IR lowering or native machine code | High | Predicted |
| 10 | Final review and follow-on IR bridge decision | Diff review, current CI, schema/data consistency and refreshed next horizon | If CI blocked, leave draft and state evidence needed | High | Predicted |

## Implemented artifacts at forecast creation

- include/reaper/akira_world.h
- src/akira_world.c
- tests/test_akira_world.c
- tools/akira_world_check.c
- CMake integration in progress

The next implementation loop continues from native build and semantic test feedback. Predicted stages are not completed until their acceptance gates pass.
