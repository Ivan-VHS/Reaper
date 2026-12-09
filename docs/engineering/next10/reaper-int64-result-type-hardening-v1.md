# NEXT-10: Reaper signed-i64 and Result/Option type checks

## Outcome
Make the C17 expression parser accept the full signed i64 literal range and make the reference type checker model the Result/Option builtins already exposed by the runtime. Preserve source spans, checked arithmetic and runtime behavior.

## Rolling horizon

| # | Stage / outcome | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect native parser, checker, runtime registrations and tests | Confirm C17 target, AST shape and runtime arities | Stay within the existing expression profile | High | Verified |
| 2 | Fold the one representable 2^63 magnitude under unary minus into INT64_MIN | Minimum literal becomes an i64 constant; positive magnitude still fails | Do not broaden numeric grammar | High | In progress |
| 3 | Register existing Result/Option builtins in the static checker | Checker arity table matches runtime registrations | Use exact runtime arities | High | In progress |
| 4 | Validate Result/Option inputs and repair zip_ok generic fallback | Negative inputs report stable diagnostics; inferred type parses | Preserve Any for unknown host values | Medium | In progress |
| 5 | Add C17 boundary regression tests | Native test covers INT64_MIN and positive overflow | Keep ABI and AST layout unchanged | High | In progress |
| 6 | Add Python type-checker regressions | Valid and invalid Result combinators are asserted | Stay within existing syntax | High | In progress |
| 7 | Run focused native and Python tests | CMake typed-expression test and Python unittest pass | Report unavailable tooling precisely | Medium | Ready |
| 8 | Run broader compiler verification | Existing verify-all and CI remain green | Repair only regressions from this change | Medium | Predicted |
| 9 | Review compatibility and diagnostics | No grammar/API/ABI changes; span covers minus through digits | Positive 2^63 remains rejected | High | Predicted |
| 10 | Review PR checks and refresh the horizon | CI evidence and remaining compiler gaps recorded | Do not merge without normal gates | High | Predicted |

## Known / Inferred / Unknown

- Known: The C17 parser creates unary nodes for minus; the typed-expression pass accepts signed 64-bit literals. The runtime registers ok, err, Option helpers, map_ok, map_err, zip_ok and zip3_ok. The static checker arity table omits this family while _call contains special-case inference.
- Inferred: Folding exactly 2^63 into a signed minimum literal is the narrowest solution without changing the AST or typed-expression ABI.
- Unknown: Whether external consumers rely on permissive Any inference for malformed combinator calls. New checks will follow the runtime's declared contracts.
## Execution update — 2026-12-09

**Implemented on this branch:** the C17 parser folds the exact signed minimum magnitude into one i64 AST literal; the type-checker now registers the existing Result/Option constructors and combinators, checks their arity and input types, and emits a valid zip_ok fallback type. Added native boundary and Python checker regressions. Registered the native typed-expression test in CMake/CTest so CI actually builds and runs it.

**Verification:** source and test changes are committed; local execution was unavailable because the shell could not resolve GitHub for a repository checkout. GitHub Actions verification is pending the pull request. No test is marked Verified until its CI result is observed.
