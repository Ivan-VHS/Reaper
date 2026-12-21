# NEXT-10 — Reaper native Typed IR function parameters v1

**Task:** Add verified typed function-parameter values to the bounded host C17 Typed IR backend.  
**Primary workstream:** Language Engineering.  
**Baseline:** `8cd83ced6f7f27aa7ddeff211c85e640c01871ff`.  
**Branch:** `feat/reaper-native-function-parameters-v1`.

## Known / Inferred / Unknown

- **Known:** Typed IR v1 already models functions and parameters. The verifier validates parameter tables, but the C17 backend rejects all non-empty parameter lists. Native C17 emission remains a bounded single-function/single-block path.
- **Inferred:** A typed parameter pseudo-instruction can bridge a verified function signature to backend SSA values without changing the existing serialized structure or zero-parameter output.
- **Unknown:** Whether the existing repository-wide CMake and target workflows pass after this change; a fresh CI run must decide that.

| # | Stage / outcome | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect ownership, continuity rules, Typed IR verifier, emitter and CMake tests | Exact source contracts and test fixtures inspected | Avoid broad compiler rewrite | High | Verified |
| 2 | Add PARAMETER opcode and verifier rule | Valid ordinal/type accepted; negative ordinal, out-of-range and mismatched type rejected | Keep enum additions append-only | High | Implemented (CI pending) |
| 3 | Extend C17 signature generation for i64/u32 arguments | Zero-argument golden output unchanged; ordered signature matches function parameter table | Preserve deterministic C names argN | High | Implemented (CI pending) |
| 4 | Lower PARAMETER SSA values to declared C arguments | Generated C uses the declared index and exact scalar type | Reject unsupported types and invalid mappings | High | Implemented (CI pending) |
| 5 | Add verifier and backend regression fixtures | Positive i64 and u32 arguments; malformed index; wrong type; unsupported parameter type; zero-argument golden preserved | Keep test modules small and readable | High | Implemented (CI pending) |
| 6 | Wire native C17 tests into CMake/CTest | Both i64 and u32 parameter tests are added to native suite | CMake path quoting across platforms | High | Implemented (CI pending) |
| 7 | Update feature matrix and self-hosting boundary notes | Docs describe only the one-function/one-block parameter slice | Do not conflate typed IR with source-level craft/calls | High | Implemented |
| 8 | Run focused native tests and complete C17 suite | CMake build + CTest green on declared CI hosts | Local shell execution may not be available through GitHub connector | Medium | Predicted |
| 9 | Compare branch workflow outcomes and inspect diff | No failing required checks; exact run/commit recorded | Leave PR draft if checks pending | High | Predicted |
| 10 | Open reviewable PR and refresh next horizon | PR links source, test, limits and follow-up work | Keep main unchanged | High | Predicted |

## Scope boundary

This patch extends the **existing verified host C17 Typed IR subset**. It does not yet connect source-level `craft` definitions/calls to the Typed IR backend, support multiple functions or blocks, implement closures, or complete Python-free bootstrap. Unsupported signatures continue to fail closed.


## Implementation record

- Appended `REAPER_TIR_OP_PARAMETER` without renumbering existing v1 opcode values.
- Verifier requires a valid parameter ordinal, no SSA operands and exact declared/result type equality.
- Host C17 backend emits ordered typed arguments and maps PARAMETER values to argument locals. Only i64/u32 parameters are accepted; other scalar/aggregate types fail closed.
- Added separate executable golden fixtures for i64 and u32 parameter lowering. The existing zero-parameter golden remains a compatibility check.
- CMake now includes dedicated parameterized i64 and u32 backend tests.
- Structural readback confirms the new source/test/doc/task files exist and the opcode/maturity references agree. Native compile and CTest execution still require CI results.
