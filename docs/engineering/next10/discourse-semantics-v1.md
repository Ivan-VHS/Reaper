# NEXT-10: Reaper Discourse Semantics v1

## Outcome

Make the seven Protocol 404-M operations executable as composable Reaper standard-library transformations using the existing :: operator. Preserve the implemented-v1 grammar, define a versioned value and result envelope, enforce bounded deterministic behavior, and provide a C17 validation boundary.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect language ownership, grammar, Semantic Core, runtime and test conventions | Repository sources and AGENTS contract read | Avoid treating reserved words as syntax | High | Verified |
| 2 | Define the seven operators and stable value/result shape | Contract review; twelve-slot record and error propagation specified | Keep prose-only ideas out of executable semantics | High | Verified |
| 3 | Implement Reaper-native pure transformations | stdlib/discourse.rpr; all seven operations and bounded helpers | Stay within implemented-v1 language syntax | High | In progress |
| 4 | Add positive and negative Reaper fixture | Exercise modes, stale patches, duplicates, budgets and composition | Reference runtime may reveal grammar assumptions | High | In progress |
| 5 | Add tree-walk and VM conformance driver | Both engines return the same success marker | VM/module path parity may be incomplete | Medium | Predicted |
| 6 | Add C17 native-boundary envelope validation | C17 API rejects malformed versions, counts and state combinations | Keep C layer as validator, not fake evaluator | High | In progress |
| 7 | Wire CMake build and native tests | CTest target executes the new C17 regression suite | Platform compiler differences | High | In progress |
| 8 | Publish normative docs and machine-readable contract | Docs, JSON contract and stdlib entry match implementation | Prevent maturity overclaim | High | Predicted |
| 9 | Run focused checks and repair regressions | Python tests, C17 build/CTest, JSON validation and complete diff review | Hosted CI required if local build unavailable | Medium | Predicted |
| 10 | Open PR and verify hosted checks | PR reviewable, branch protected, CI results inspected | Required reviewers/checks may be pending | Medium | Predicted |

## Known / Inferred / Unknown

**Known**
- Reaper owns grammar, semantics, standard-library policy and self-hosted language work.
- The implemented syntax profile includes function calls, lists and :: composition.
- The reference runtime supports module imports; the VM has separate maturity.
- C17 is the declared native standard and disallows VLAs under repository policy.

**Inferred**
- A pure, immutable standard-library layer is the lowest-risk way to make these discourse concepts executable without inventing parser productions.
- A C17 boundary validator is useful for future native consumers even though it does not lower or execute the transformations.

**Unknown**
- Whether the bytecode VM accepts every module/collection operation used by this new fixture.
- Whether all hosted CI checks are enabled and green on the final PR head.
- Native compiler/IR support for the new value shape; no parity is assumed.

## Execution notes

The source module and fixtures are committed on feat/discourse-semantics-v1. Update this forecast after the first runtime/CI result. Do not mark a stage Verified without its actual output.
