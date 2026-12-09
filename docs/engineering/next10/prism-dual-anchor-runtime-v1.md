# Prism Dual-Anchor Runtime v1 — NEXT-10

**Task:** `prism-dual-anchor-runtime-v1`  
**Repository:** `Ivan-VHS/Reaper`  
**Branch:** `feat/prism-dual-anchor-runtime-v1`  
**Primary workstream:** Language Engineering  
**Primary language:** Reaper  
**Supporting implementation:** C17 native runtime contract  
**Goal:** Implement an executable, bounded two-anchor Prism slice in the Reaper reference runtime and a corresponding native C17 plan executor.

## Known / Inferred / Unknown

- **Known:** Reaper's Python reference runtime owns current source semantics; tree-walk and VM share `Interpreter._call`. Existing syntax supports functions, maps, lists and built-ins, so the first slice can avoid grammar changes.
- **Known:** Repository policy requires one changed C implementation file and regression coverage for executable-source tasks, while keeping Reaper as the semantic owner.
- **Inferred:** A map-configured built-in API is the least disruptive way to expose `osnova`, `vtoraya`, `prism`, and execution/inspection operations.
- **Unknown:** Native parser/compiler lowering for Prism is not part of this increment; the C contract is a bounded native executor API, not proof of native `.rpr` lowering or AOT parity.

## Rolling horizon

| # | Stage / outcome | Dependency and acceptance evidence | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Confirm semantic ownership and runtime integration point | Read repository policies, runtime, syntax, test and CMake ownership | Avoid a second grammar; use shared builtin dispatch | High | Verified |
| 2 | Define the two-anchor runtime contract | Explicit supported invariants, capabilities, ordering, limits, rollback and return shape | Reject underspecified/unknown options rather than silently ignoring them | High | Implemented |
| 3 | Implement Reaper reference-runtime Prism engine | `reaper/prism.py`: both anchors, saturation, slice projection, refract, synthesis, guards, weave/compose, inspect/diff/rollback | Keep source values detached from mutable working copies; external side effects are outside rollback | High | Implemented |
| 4 | Bind Prism API into tree-walk and VM built-ins | `reaper/runtime.py` registers the API in the shared `Interpreter._call` builtin path; regression cases target tree-walk and VM | No parser or bytecode opcode fork | High | Integrated; execution pending |
| 5 | Implement the native C17 bounded executor | `include/reaper/prism_runtime.h` and `src/prism_runtime.c`: bounded ABI, caller-owned baseline/step checkpoints, non-overlap validation, fallback, trace, verify and rollback | No heap allocation; callback failure and rollback failure are distinct statuses | Medium | Implemented; build pending |
| 6 | Add positive, negative, boundary and replay tests | `tests/test_prism_runtime.py`, `tests/test_prism_example.py`, and `tests/test_prism_runtime.c` cover both engines, invariants, bounds, lineage, fallback and transaction rollback | Checks have been authored but not executed in this environment | High | Authored; execution pending |
| 7 | Integrate C target and CTest registration | `reaper_prism_runtime` is linked through `reaper_core`; native CTest and two focused Python tests are registered | Preserve declared C17 and warning policy | High | Integrated; build pending |
| 8 | Add canonical documentation and executable examples | `docs/PRISM_DUAL_ANCHOR_RUNTIME_V1.md`, `LANGUAGE.md`, and `examples/prism_dual_anchor.rpr` describe and exercise the supported API | Do not claim parser syntax, typed IR or native `.rpr` lowering | High | Implemented |
| 9 | Run verification and review the full diff | Focused Python suites, C17 native tests and language gate are registered on PR head `69fd487aa3af98c656b70b1feda3a23f1114880e` | Local clone was blocked by unavailable DNS; Actions are queued and have not produced test results yet | Medium | CI queued; result pending |
| 10 | Commit the focused branch and open a reviewable PR | Draft PR [#733](https://github.com/Ivan-VHS/Reaper/pull/733) contains the task manifest, forecast, runtime, C17 ABI, tests, CMake, docs and example | Keep PR in draft until CI evidence is available; do not merge or bypass required checks | High | Draft PR opened |

## Acceptance invariants

1. A Prism is invalid unless both `OsnovaAnchor` and `VtorayaAnchor` are explicitly supplied.
2. Secondary capabilities are named Reaper callables; unknown, duplicate or unbounded steps are rejected.
3. The ordered plan is explicit and bounded by both interpreter and Osnova limits.
4. The baseline is captured before execution; capability callbacks receive detached, bounded values.
5. Every attempted step is recorded with its source and outcome.
6. Failed execution restores the original baseline unless the caller explicitly selects fail-fast behavior.
7. Reaper source runs identically through tree-walk and VM dispatch for the supported slice.
8. The C17 executor uses caller-owned checkpoint storage, no hidden allocation and the same two-anchor ownership split.

## Scope boundary

This increment does not add new grammar tokens, source-level `anchor` blocks, a complete effect/type system for capabilities, automatic external plugin loading, asynchronous scheduling, native compiler lowering, or unrestricted rollback of external side effects. Such effects remain excluded unless represented by explicit bounded callbacks and caller-provided compensation.

## Implementation checkpoint

- **Implemented:** reference-runtime anchors and Prism operations, source-value snapshots and bounds, project-slice lineage, C17 native executor, CMake/CTest wiring, task manifest, docs and executable example.
- **Authored, not yet verified:** Python tree-walk/VM tests and C17 native tests. No successful test command has been observed yet.
- **Blocked locally:** repository checkout and builds; `git clone` failed because this execution environment could not resolve `github.com`.
- **CI state:** on PR head `69fd487aa3af98c656b70b1feda3a23f1114880e`, Reaper CI, Native C, C + GitHub Language Gate, repository quality and related policy workflows are queued. No pass/fail conclusions are available yet.
- **Not implemented by design:** Prism grammar syntax, a full static effect/type system, host-side-effect compensation, automatic DAG scheduling and native `.rpr` compiler lowering.
