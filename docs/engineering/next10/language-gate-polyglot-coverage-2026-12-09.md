# NEXT-10: GitHub language-gate polyglot coverage

**Date:** 2026-12-09  
**Repository:** Ivan-VHS/Reaper  
**Primary workstream:** Language Engineering  
**Task:** Make the C + GitHub language gate recognize the repository's declared source surfaces and require a meaningful C implementation anchor.

## Rolling forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect the existing C validator, tests, action, workflow and language map | Read complete source and record current revisions | Multiple copies of an extension map may exist | High | Verified |
| 2 | Reconcile extension coverage with VHS language ownership | Confirm YNI, OCaml, Erlang, WebAssembly and C++ header identities against language policy | A suffix must not be mistaken for executable runtime support | High | Verified |
| 3 | Add missing source-extension mappings to the bounded C validator | Add positive and negative coverage for .yni, .ml, .mli, .erl, .hrl, .wat, .wast and .hxx | Workflow-level filtering may still skip a recognized suffix | High | Implemented |
| 4 | Tighten the meaningful-C implementation anchor | Exclude test, example, fixture, generated, vendor, documentation and workflow paths; retain actual tools/ implementations | Legitimate source under unusual directories needs explicit review | High | Implemented |
| 5 | Add C regression tests for new languages and excluded anchor paths | Strict C17 test binary passes all positive and negative cases | Incorrect path classification or parser regression | High | Implemented |
| 6 | Synchronize workflow filter, machine-readable map and bridge documentation | All sources reflect the same extension map; deleted paths are not treated as additions | Map/regex drift; inspect the resulting diff | High | Implemented |
| 7 | Run strict C17 build and regression tests | Compile with strict warnings and execute tests | Local toolchain or hosted runner differences | Medium | Pending (queued) |
| 8 | Validate task manifest and changed-path semantics | Exactly one task manifest; selected primary language; all edited source paths represented | Manifest correctness does not prove runtime support | High | Verified |
| 9 | Open a reviewable PR and inspect its checks | PR targets main; no direct push to protected main; language gate runs | Workflow permissions or runner failures | Medium | Ready |
| 10 | Reforecast from CI evidence and close the loop | Inspect the hosted C17 build, language gate and static analysis results | Do not claim untested runtimes are supported | High | Pending |

## Known / Inferred / Unknown

**Known**
- Reaper owns shared language policy and orchestration.
- The C + GitHub bridge requires a meaningful changed .c implementation and regression coverage for code PRs.
- YNI .yni is a bounded domain-specific manifest language owned by Ynifed.
- The existing validator already maps multiple native, managed, scripting and ecosystem-specific source surfaces.

**Inferred**
- Missing YNI and polyglot extension mappings could cause changes in those languages to bypass the PR language gate.
- C files under examples, fixtures, generated, vendor, documentation and workflow paths should not satisfy the implementation-anchor requirement.
- Deleted source paths should not count as changed implementation files.

**Unknown**
- The GitHub Actions result for this branch until the hosted workflow runs.
- Whether each catalogued language has a verified executable adapter; this task does not promote language maturity.
- Whether future language packs introduce source types beyond the current declared catalogue.

## Execution evidence

- Implemented the C extension map, language-ID length bound and meaningful-anchor path classification.
- Added regression cases for YNI, OCaml, Erlang, WebAssembly and excluded C paths.
- Synchronized the Actions source filter and machine-readable language-routing map.
- Task manifest parsed and its required fields, primary-language selection and C anchor selection were checked.
- Draft PR #745 is open against main; the latest C17 and language-gate jobs are queued.
- CI results are not yet verified; do not treat queued checks as passing.
