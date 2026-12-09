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
| 2 | Define the two-anchor runtime contract | Explicit supported invariants, capabilities, ordering, limits, rollback and return shape | Reject underspecified/unknown options rather than silently ignoring them | High | Ready |
| 3 | Implement Reaper reference-runtime Prism engine | `osnova`, `vtoraya`, `prism`, bounded `saturate`, safe snapshots and lineage ledger | Keep source values detached from mutable working copies | High | Predicted |
| 4 | Bind Prism API into tree-walk and VM built-ins | Both engines execute the same Reaper program with the same result | No parser or bytecode opcode fork | High | Predicted |
| 5 | Implement the native C17 bounded executor | Public ABI, caller-owned checkpoint buffer, deterministic plan, fallback, verify and rollback callbacks | No heap allocation; explicit callback and buffer ownership | Medium | Predicted |
| 6 | Add positive, negative, boundary and replay tests | Reaper tests for both engines; C tests for plan validation, fallback, failure and rollback | Keep resource limits small and deterministic | High | Predicted |
| 7 | Integrate C target and CTest registration | New static target linked through `reaper_core`; native test discovered by CTest | Preserve declared C17 and warning policy | High | Predicted |
| 8 | Add canonical documentation and executable examples | Document the exact supported slice and non-goals; example runs in tests | Do not claim parser syntax, typed IR or native `.rpr` lowering | High | Predicted |
| 9 | Run verification and review the full diff | Python Prism suite, relevant existing runtime suite, C17 compile/test where environment permits | GitHub connector cannot itself execute builds; use local checkout or CI evidence | Medium | Predicted |
| 10 | Commit the focused branch and open a reviewable PR | Exact changed paths, commits, check results and limitations recorded | Never merge or bypass required checks | High | Predicted |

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
