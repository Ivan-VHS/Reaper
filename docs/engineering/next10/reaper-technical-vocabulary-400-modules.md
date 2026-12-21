# NEXT-10 — Reaper Technical Vocabulary 400 Modules

**Task:** `technical-vocabulary-modules-v1`  
**Repository:** `Ivan-VHS/Reaper`  
**Primary workstream:** Language Engineering  
**Source of scope:** user-supplied glossary, 2026-12-11

## Known / Inferred / Unknown

- **Known:** the glossary contains exactly 400 top-level terms; parenthetical aliases may contain commas.
- **Known:** Reaper `.rpr` uses the repository's `export craft`, `yield`, list and validation conventions.
- **Known:** labels do not define the behavior, host APIs, ABI or maturity of the named technologies.
- **Inferred:** 13 conceptual layers provide a navigable taxonomy without changing source order.
- **Unknown:** whether every new source module passes every supported engine until CI reports on this branch.
- **Unknown:** which named technologies should receive executable implementations; those require separate behavior specifications and conformance tests.

## Rolling forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect glossary, Reaper conventions, task-plan schema and branch | Confirm 400 terms; inspect `AGENTS.md`, `.rpr` examples and gate schema | Preserve balanced-parenthesis aliases | High | Verified |
| 2 | Define 13 layers and stable term IDs | Every term maps to one layer and has a unique ordinal ID | Reclassify ambiguous entries without changing source order | Medium | Ready |
| 3 | Generate 400 independent term modules | One `.rpr` file per term; exact original wording and aliases preserved | Regenerate from source list on drift | High | Ready |
| 4 | Generate layer manifests and central index | Each term and module path appears exactly once | Reconcile per-layer counts | High | Ready |
| 5 | Add C17 integrity checker and regression tests | Strict-warning C17 build; positive, negative, duplicate and missing cases | Keep checker structural, not domain implementation | Medium | Ready |
| 6 | Add task manifest and focused CI workflow | Schema-valid task plan; gate sees C17 source and tests | Fix task manifest or changed-file policy failures | High | Ready |
| 7 | Run structural and Reaper checks | C test pass; all modules enumerated; CLI checks and runs index | Use CI if full checkout is unavailable locally | Medium | Ready |
| 8 | Review changed paths and taxonomy coverage | Exactly 400 term modules, 13 layers and one index; no unrelated edits | Rebuild generated files when any count differs | High | Ready |
| 9 | Open PR and inspect required CI evidence | PR targets `main`; green checks only count as verified | Leave PR open when review or CI is pending | High | Ready |
| 10 | Deliver branch/PR handoff and residual boundaries | Link exact commit, PR and CI status | Keep later executable implementations as separate tasks | High | Ready |

## Delivery boundary

This change delivers a Reaper-native technical vocabulary catalogue and its integrity infrastructure. It does not implement all 400 named technologies. Each later executable implementation needs explicit behavior, effects/capabilities, failure semantics, resource limits, conformance cases and target evidence.
