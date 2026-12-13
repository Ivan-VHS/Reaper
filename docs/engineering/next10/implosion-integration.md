# Implosion integration — NEXT-10 forecast

**Task:** Integrate controlled inward consolidation into Reaper and Kungen without conflating their domains.  
**Branch:** `feature/implosion-integration`  
**Date:** 2026-12-13  
**Known / Inferred / Unknown**

- **Known:** Reaper has a native C17 `ReaperIrModule`, checked constant folding and a native optimizer test target. Kungen has a canonical THE QUIET FORM standard, a core methodology, documented practice permissions and strict documentation checks.
- **Inferred:** A backward dependency closure is the appropriate implementation of structural compaction for the current pure, topologically ordered Reaper IR.
- **Unknown:** This branch's remote CI result, compiler behavior on all supported hosts, and whether later Reaper IR variants have full effect metadata. No claim is made about those unknowns.

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect both repositories and select canonical owners | Read repo policy, IR API, tests, Kungen methodology and documentation controls | Scope mismatch; retain repository-specific ownership | High | Verified |
| 2 | Define shared concept and domain boundaries | Separate metaphor, compiler optimization and movement methodology | Metaphor overreach; prohibit physical/medical equivalence claims | High | Verified |
| 3 | Implement verified native IR compaction | C17 implementation preserves terminal RETURN and every possibly trapping checked operation; only total dead computations are removed | Unknown effects; fail closed | High | Implemented; CI pending |
| 4 | Compose constant folding and compaction | Executable optimizer API and observable removal count | Preserve the existing fixed-point API | High | Implemented; CI pending |
| 5 | Add positive, negative and boundary tests | Native optimizer regression target; includes checked-trap preservation, typed-executor diagnostic preservation, source spans, in-place operation and malformed RETURN shapes | Test fixture or platform issues | High | Authored; CI pending |
| 6 | Publish Reaper's pass contract | Distinguish native C17 IR from serialized `reaper.ir.v1` and Python VM IR | Avoid claiming full compiler-pipeline parity | High | Documented |
| 7 | Publish Kungen's method chapter | THE QUIET FORM, core methodology, safety and practice-mode links | Avoid injury-promoting compression drills | High | Documented in companion PR |
| 8 | Synchronize indexes and glossary | MkDocs strict navigation, glossary and documentation owner; stale legacy links repaired | Broken relative links or nav ordering | High | Updated; build pending |
| 9 | Run build, tests and documentation checks | Fresh workflow evidence for the final branch heads | Remote CI may reveal host-specific defects or require workflow approval | Medium | Running / pending |
| 10 | Review pull requests and record unresolved gates | Reaper PR #843 and Kungen PR #23; report final CI state | Do not merge or claim verification without evidence | High | Open; not merged |

## Scope and invariants

- Reaper owns the optimizer implementation, its versioned API and executable regression tests.
- Kungen owns the physical-practice interpretation, lesson criteria and safety conditions.
- Neither repository can redefine the other's normative domain.
- No source keyword, operator glyph, ABI, serialized IR schema, historic lineage claim or medical claim is added by metaphor.
- A future effectful IR opcode must be preserved by an explicit effect policy or rejected by the pass.

## Reforecast after implementation

The immediate gate is the current PR CI for the native C17 optimizer tests and strict Kungen documentation build. Both remain pending; the forecast must be refreshed from actual results and no remote test pass is assumed.
