# Ecosystem Synthesis v1 — NEXT-10

**Status:** implementation forecast  
**Task:** turn the nine connected Ivan-VHS repositories into one evidence-aware Reaper synthesis layer without flattening ownership or copying domain engines.  
**Branch:** `feature/ecosystem-synthesis-v1`  
**Primary workstream:** Language Engineering  
**Primary implementation anchor:** C17 admission gate plus Reaper host-side synthesis planner.

## Outcome and non-goals

Deliver a versioned nine-repository capability registry, original cross-domain synthesis patterns, a deterministic plan builder, a fail-closed native admission gate, tests and operating documentation.

This task does not move source files from peer repositories, rewrite specialist grammars, execute foreign code, install drivers, write hardware, alter DAK kernel state, render audio, prove open mathematical claims, or merge pull requests automatically. Pattern maturity begins at `design-seed`.

## NEXT-10 horizon

| # | Stage / outcome | Dependency and reason | Acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Freeze repository inventory and synthesis boundaries | Root trees, READMEs, source anchors and peer ownership contracts inspected | Nine repositories are named; each has an owner, anchors and non-negotiable boundary | Some nested source is not yet inspected; mark anchors as discovery pointers, not exhaustive inventory | High | Verified |
| 2 | Publish this task forecast and open an isolated feature branch | Required by Reaper engineering agreement; main remains untouched | Forecast is committed to the feature branch | Branch may already exist; inspect before retry | High | Verified |
| 3 | Add the machine-readable nine-repository synthesis registry | Stage 1; gives synthesis inputs one versioned source of truth | JSON parses, IDs are unique, repository count is exactly nine, patterns reference known IDs | Historical eight-repo map remains immutable; publish a new versioned registry | High | Verified |
| 4 | Implement the deterministic Python synthesis planner | Registry first; Reaper host tools own orchestration | Positive, invalid-input, unknown-ID and stable-order tests pass | Keep outputs as plans, not implied executable imports | High | Verified |
| 5 | Implement a bounded C17 federation admission gate | Registry and policy contract; C17 is the required native anchor | Strict metadata validation; admission denied by default; full evidence and grants required | The gate evaluates evidence fields only; never runs an adapter | High | Verified |
| 6 | Integrate native library and regression test into CMake | Stage 5; preserve existing target and ABI boundaries | Root target is linked and registered; isolated target configure/build/CTest passes | Root Reaper configure/build remains unverified in this environment | Medium | In progress |
| 7 | Add six original cross-domain synthesis patterns | Repositories and semantics inspected; avoid source duplication | Each pattern has distinct inputs, generated idea, dependencies and measurable gates | Reduce overlap by keeping each pattern's outcome specific | High | Verified |
| 8 | Add documentation and source/ownership map | Registry and patterns stable | Explicit distinction between known, inferred and unknown; no unsupported runtime claims | Don't overstate completeness of repository inspection | High | Verified |
| 9 | Run focused validation and review the full diff | All implementation stages | 11 Python tests pass; C17 target builds in isolated CMake and CTest; JSON parses | Full root build/CI and the complete diff review remain pending PR validation | Medium | In progress |
| 10 | Open a reviewable pull request and report evidence | Verified feature branch | PR points to main, includes tests and boundaries; not auto-merged | CI and human approval remain external merge gates | High | Ready |

## Execution checkpoint — 11 December 2026

Implemented on the feature branch:
- Nine-repository versioned registry and six cross-domain synthesis patterns.
- Deterministic plan builder and overlap ranking, with strict registry validation and detached plan payloads.
- C17 federation gate with repository/path/digest checks, exact adapter-version matching, evidence requirements and explicit effect subset checks.
- CMake leaf target and regression-test registration, plus task manifest and architecture documentation.

Observed local verification:
- Python: 11/11 synthesis unit tests passed.
- C17: federation gate compiled with `-std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror`; standalone CMake build succeeded; CTest 1/1 passed.
- JSON: registry parsed successfully.

Not verified: the full Reaper CMake configure/build, complete Reaper test suite, CI on GitHub, or actual adapter execution. A local Git clone was blocked by unavailable DNS/network access. The connected GitHub file action does not permit the repository `/languages` endpoint.

## Known / Inferred / Unknown

**Known:** the connected account exposes nine repositories. Their root trees, README capability boundaries, Reaper's language fabric/work router, existing Reaper semantic DAG, transactions, DAK/Pytyliki bridges, and selected C/native subsystem anchors were inspected. The Reaper repository requires C17 implementation coverage for code changes and preserves peer ownership.

**Inferred:** the highest-value new work is a synthesis planner and admission contract that compose capabilities while retaining source-of-truth ownership. The six proposed patterns are design seeds until implementations pass each owning repository's checks.

**Unknown:** the complete contents of every file in every repository have not been read line by line. The connector rejected the GitHub `/languages` endpoint, so current Linguist byte-count inventories could not be obtained. No cross-repository build, runtime, hardware, audio or kernel execution has yet been performed.

## Execution rule

Proceed through the ready stages on this branch. Do not infer execution readiness from registry presence. Reforecast after discoveries; never claim a test or integration that was not actually run.
