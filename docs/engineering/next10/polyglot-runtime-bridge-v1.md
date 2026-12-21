# NEXT-10 — Polyglot Runtime Bridge v1

**Repository:** Ivan-VHS/Reaper  
**Primary stream:** Language Engineering  
**Baseline:** inspected \`main\` before implementation  
**Execution rule:** deliver the bounded adapter boundary without claiming that third-party language runtimes are bundled.

## Known / Inferred / Unknown

- **Known:** Reaper already defines VHS Language Fabric v1, \`vhs.module-call.v1\`, a 55-entry toolchain catalogue and inspect-only-by-default foreign-language policy.
- **Known:** the repository's native standard is C17; native leaves are built through CMake and tested through CTest.
- **Inferred:** a generic adapter registry is the smallest executable bridge that can be integrated without changing Reaper grammar or inventing foreign semantic equivalence.
- **Unknown:** which specific language runtimes and adapters are installed on the user's host; this task does not probe or install them.

## Rolling forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1 | Inspect VLF, module-call, repository routing and build contracts | Read source contracts, AGENTS and CMake | Missing schema/source would block; retrieved current files | High | Verified |
| 2 | Define fixed C17 adapter ABI and fail-closed policy | Match language/runtime identity, capabilities, budgets and host authorization | Avoid duplicating VHS-IR; route calls only | High | Verified |
| 3 | Implement bounded registry and dispatch | Strict C17 compile; no heap allocation; JSON bounds | JSON parser complexity; depth and byte limits bound it | High | Verified |
| 4 | Add positive, negative and malformed-input tests | Strict compiler run, sanitizer run and CTest pass | Host callback remains trusted code | High | Verified |
| 5 | Integrate standalone CMake target and core aggregate | Root CMake patch registers library and test target | Full root build not run in this task environment | High | In progress |
| 6 | Add module-call/adapter documentation and task manifest | Paths, policies and implementation status agree | Avoid claiming bundled foreign runtimes | High | Ready |
| 7 | Run strict compiler, sanitizer and CTest checks | Exact commands and output recorded | Sanitizer support is host-specific | High | Verified |
| 8 | Review security and ABI failure paths | Token callback, exact IDs, output bounds, inspect-only defaults | No in-process sandbox claim | High | Verified |
| 9 | Check language-host integration boundary | Confirm exported target; identify first adapter implementation task | Runtime installs remain unknown | Medium | Ready |
| 10 | Review changed paths and open focused PR | One C implementation, tests, manifest, docs, PR checks | Full CI must run on GitHub | High | In progress |

## Execution notes

- Strict local build passed:
  \`gcc -std=c17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror ...\`
- Standalone CMake build and CTest passed: \`1/1\`.
- AddressSanitizer and UndefinedBehaviorSanitizer test run passed.
- Root CMake target integration has been committed to the feature branch; a full root configure/build and GitHub CI remain to be observed.
- No language-specific runtime is registered or enabled by this module alone.
