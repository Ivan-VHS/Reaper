# NEXT-10: Reaper Discourse Semantics v1

## Outcome

Implement the seven Protocol 404-M operations as composable Reaper standard-library semantics using the existing :: pipeline. Preserve implemented-v1 grammar, version the value/result envelope, bound every collection and lifecycle, and expose a meaningful C17 boundary contract.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect language ownership, grammar, Semantic Core, runtime and repository policy | Reaper language profile, module loader, pipeline, CMake, tests and AGENTS contracts inspected | None remaining for current scope | High | Verified |
| 2 | Define seven operators, value model and error propagation | Twelve-slot immutable value, tagged result, stable diagnostic family and bounded limits documented | Avoid turning descriptive prose into hidden host effects | High | Verified |
| 3 | Implement seven Reaper-native transformations | stdlib/discourse.rpr exports constructor, validator, seven operations, scope check and result helpers | Runtime semantics still require execution evidence | High | Implemented; runtime unverified |
| 4 | Add positive and negative Reaper fixture | tests/discourse_semantics.rpr covers all operations, route modes, patch sequencing, duplicate facets, stale patches, closed jurisdiction, bounded focus and invalid cadence | Fixture syntax/module load could expose runtime incompatibility | High | Implemented; execution pending |
| 5 | Run tree-walk and bytecode VM parity tests | tests/test_discourse_semantics.py drives the same Reaper fixture through both engines | VM/module support may differ | Medium | Test driver implemented; results pending |
| 6 | Implement native C17 boundary contract | Public header, strict UTF-8/code-point limits, route reason/state, jurisdiction closure, bounds and error envelope | Does not lower or execute Reaper operations | High | Implemented; native compile/test pending |
| 7 | Integrate native and reference tests in CMake/CTest | reaper_discourse library plus C and Python test targets, install header/library | CMake/compiler/CTest results not yet observed | High | Implemented; build pending |
| 8 | Publish normative docs and machine-readable contract | Discourse Semantics v1, JSON contract, stdlib README and feature matrix updated | Keep maturity labels precise | High | Implemented |
| 9 | Run focused checks, repair failures and inspect final diff | Python treewalk/VM tests, C17 strict build/CTest, JSON parsing, CMake configure and full PR diff | This session has no checked-out repo or installed Reaper package; hosted CI must provide execution evidence | High | Pending verification |
| 10 | Open PR and check hosted automation | PR #735 is open against main; inspect checks/reviews and keep merge separate from implementation | API-authored follow-up commits may not start new workflow runs | High | PR open; checks pending |

## Known / Inferred / Unknown

**Known**
- The implemented grammar profile already accepts module import, list values, ordinary calls and the :: pipeline.
- Reaper :: inserts the left operand as the first argument.
- The reference runtime and bytecode VM are separate execution paths.
- C17 is the native standard and the repository rejects VLAs.
- A standard-library module can express these operations without reserving new lexer tokens or changing the base grammar.
- The PR branch includes the Reaper source module, tests, C17 API, CMake wiring and v1 contracts.

**Inferred**
- An immutable Reaper value with tagged results is the least disruptive first language implementation.
- The native validator is a useful boundary for future compiler/runtime consumers, but it is not a substitute for native lowering.

**Unknown**
- Whether the full new Reaper fixture passes on both engines.
- Whether the new C17 target compiles cleanly on the project's supported toolchains.
- Whether hosted checks have completed against the latest PR head rather than an earlier commit.
- Native Typed AST/IR and code-generation parity for these operations remains unimplemented.

## Execution record

- Pull request: https://github.com/Ivan-VHS/Reaper/pull/735
- Branch: feat/discourse-semantics-v1
- Latest implementation commits include UTF-8/code-point parity, mandatory route reasons and the default-general-only empty topic set.
- Local execution could not be performed in this session: the environment has no checked-out Reaper source tree or installed reaper package.
- Do not mark runtime or native tests verified until CI or a local checkout supplies actual passing output.
