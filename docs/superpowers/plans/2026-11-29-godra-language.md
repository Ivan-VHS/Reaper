# GodRa cross-platform interlanguage v0.1 — implementation plan

**Spec:** docs/GODRA_LANGUAGE_SPEC.md  
**Baseline:** Reaper main c3d89dd91da880e523867bd8d0724a6edc6b3cf6; Pytyliki main 41edd2bd33fbf554c8a8cbdc1ddd97847e1f9a53  
**Branches:** feat/godra-operator-language-0.1 in both repositories  
**Delivery:** two reviewable PRs; no direct writes to main.

## Global constraints

- Reaper is the canonical home of the language specification and native C17 front-end.
- Pytyliki must implement the same grammar in strict C11, without a Python runtime or dependency.
- .rpr remains unchanged. GodRa uses .gdr and an explicit checker command.
- The C implementation must be deterministic, bounded, offline and read-only.
- A ⊢ statement is an obligation, not a proof.
- Keep the Kaskad bridge statuses and do not conflate Nijenhuis and Haantjes torsion.
- New code is strict C11-compatible, so it can be built in both projects.

## Task 1 — conformance tests (RED)

Add C tests for:
- symbolic Nijenhuis/Lax example;
- equivalent ASCII example;
- empty source and statement separators;
- malformed UTF-8;
- missing expression and missing delimiters;
- duplicate definitions;
- malformed lambda;
- repeat count over the hard limit;
- deeply nested expressions/repeat blocks;
- stable line/column diagnostics.

Expected before implementation: the new test target cannot build because the GodRa API is not yet present.

## Task 2 — shared language core

Implement godra_check(source, error) in a dependency-free C11 module:
- bounded UTF-8 lexer with token and source limits;
- exact symbolic/ASCII aliases;
- Pratt expression parser with the precedence table in the spec;
- section, binding, assertion and bounded-repeat statements;
- duplicate-binding detection and deterministic diagnostics;
- complete cleanup on success and failure.

## Task 3 — Reaper integration

- Add include/reaper/godra.h and src/godra.c to reaper_core.
- Add reaper-godra FILE.gdr checker executable.
- Add native C tests to CMake/CTest.
- Add a canonical .gdr example and link the specification from the language documentation.

## Task 4 — Pytyliki integration

- Add the same public API as src/godra.h and a strict C11 src/godra.c.
- Add pytyliki-godra FILE.gdr executable.
- Add C conformance tests and include the module in CMake.
- Add a compatibility note tying the implementation to the Reaper-owned specification.

## Task 5 — parity and verification

- Compare the positive/negative fixture corpus in both repositories.
- Build both projects with their strict warning sets.
- Run the focused CTest target and each repository's full available test suite.
- Inspect PR diffs and CI results; record failures rather than inferring success.

## Interfaces

- Public validation API: int godra_check(const char *source, GodRaError *error).
- Public error record: stable code, message, one-based line and Unicode code-point column.
- Both implementations expose the same function and error contract.
- Both CLI tools return 0 for a valid file, 1 for invalid source, and 2 for usage/read errors.

## Review focus

- UTF-8 continuation bytes and multi-byte symbolic operators.
- Operator/lambda braces must not be confused with statement blocks.
- Integer overflow while parsing repeat bounds.
- Empty/trailing statements and EOF without final newline.
- All allocated token/name storage is released on every failure path.
- A proposition must never be labelled "proved" by syntax validation alone.

## Completion contract

A task is complete only after the named C test target has run and its output has been read. Final completion requires both project builds, focused tests, full available test suites, and independent PR review. If repository-hosted CI is the only available executor, report the exact workflow state and do not claim local verification.
