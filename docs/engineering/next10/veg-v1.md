# NEXT-10: Veg Ecological Core v1

**Outcome:** add one importable Reaper ecological-cultivation module, a bounded C17 fixed-point metrics primitive and regression evidence.

## Known / Inferred / Unknown

- Known: Reaper source modules are imported by path and run through the Python reference runtime. The native AOT path does not promise parity for collection-heavy source modules.
- Known: executable-source changes require a meaningful C17 implementation anchor, regression tests and one task manifest.
- Inferred: domain semantics belong in Reaper; C should own only deterministic low-level arithmetic reusable by native embedders.
- Unknown: authoritative local agronomic datasets, reporting laws and approved emissions factors. The module leaves these as caller-supplied inputs.

## Rolling stages

| # | Outcome | Acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect language contracts, source ownership and tests | README, runtime builtins, import fixtures and policies inspected | Remote checkout unavailable; use repository API and CI | High | Verified |
| 2 | Freeze domain boundaries and units | Export table and evidence limits documented | Measurement bases differ; caller declares basis | High | Verified |
| 3 | Implement pure Reaper module | 20 exported domain operations | Grammar mismatch; source fixture gates integration | High | Implemented |
| 4 | Add source-level positive/negative/boundary fixture | Veg conformance source file | Runtime semantics need CI execution | High | Implemented |
| 5 | Add Python unittest entry point | Interpreter-backed unittest | Test invocation may vary; use repository unittest target | High | Implemented |
| 6 | Add overflow-safe C17 metrics primitives | Header/source with fixed limits and typed errors | Integer corner cases; native unit tests | High | Implemented |
| 7 | Integrate C library and tests into CMake/CTest | Static target and native test target | Compiler warnings; repository warning flags retained | High | Implemented |
| 8 | Document API usage and evidence limits | Standard-library index and domain reference | Avoid certification and AOT parity overclaims | High | Implemented |
| 9 | Validate clean checkout and inspect CI evidence | Python fixture and CTest pass on CI | Local GitHub DNS unavailable in this session | Medium | Pending CI |
| 10 | Review diff and deliver PR with exact evidence | Draft PR against protected main; verified checks reported accurately | CI failure requires focused follow-up commit | High | In progress |

## Verification boundary

Local clone failed because outbound GitHub DNS was unavailable. No local Python or CMake test result is claimed. The feature is submitted on a focused branch; CI must provide the execution evidence.
