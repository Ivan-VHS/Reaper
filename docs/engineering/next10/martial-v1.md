# Martial Guardian native module — NEXT-10 forecast

**Task:** Add twenty pure Martial Guardian scoring functions to Reaper, a matching bounded C17 host API, and evidence that the Reaper source can run as a native AOT executable without the Python reference runtime.

## Known / Inferred / Unknown

- **Known:** Reaper owns new general-purpose and domain-policy source. The canonical source format is `.rpr`; the native AOT subset supports integer craft functions, branches, checked arithmetic and console output.
- **Known:** Native AOT does not imply that the Python reference runtime has been retired. The generated executable is the Python-independent delivery target for this module.
- **Known:** The repository requires a meaningful C17 implementation anchor, regression tests, and a task manifest for executable-source changes.
- **Inferred:** Eight bounded training metrics and profile-specific integer weights express the supplied martial-arts labels as deterministic game-domain functions without inventing device or real-world combat effects.
- **Unknown:** This change does not establish general Reaper backend parity, full module-import support in native AOT, or Python-runtime removal elsewhere in the repository.

## Rolling ten-stage horizon

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Define the 20 profile IDs and eight input metrics | Map every requested label to one stable ASCII function; all weights sum to 100 | Recheck any table mismatch before committing | High | Verified |
| 2 | Implement the Reaper module | Every function is pure, bounded and returns a deterministic score or `-1` | Keep to scalar operations supported by the native compiler | High | In progress — CI pending |
| 3 | Implement the C17 companion API | C17 header/source; fixed-size tables; checked arguments; no output mutation on failure | Keep the companion independent of undocumented FFI | High | In progress — CI pending |
| 4 | Add Reaper runtime conformance | Tree-walk and VM agree on all twenty fixtures and malformed inputs | Use the same numeric expected values across engines | High | Ready |
| 5 | Add native AOT conformance | Build and execute the combined Reaper module and driver; compare every emitted score | If a source feature is not lowered, reduce to the documented scalar subset rather than adding a fake fallback | Medium | In progress — CI pending |
| 6 | Add C17 regression tests | Cover all profile rows, 0/100 boundaries, invalid IDs, null pointers and output preservation | Ensure assertions remain active in Release builds | High | In progress — CI pending |
| 7 | Integrate CMake targets and tests | C17 library and test executable build under declared warning policy; CTest includes the new test | Avoid coupling the domain library to unrelated core targets | High | In progress — CI pending |
| 8 | Document the API and migration boundary | Inputs, scoring rule, exported names and native-AOT qualification are explicit | Do not claim the whole Reaper runtime is Python-free | High | Verified |
| 9 | Run focused and repository CI checks | Reaper runtime tests, native AOT test, C17 test, build and CI statuses pass | Hosted runner results may take time; report only observed runs | Medium | In progress — Actions checks queued |
| 10 | Review the diff and publish a focused PR | All changed files reviewed; PR contains evidence and known limits | Keep main unchanged until required checks and review complete | High | In progress — PR #703 open |

## Non-goals

- No changes to Reaper grammar, AST, IR, runtime semantics, or public ABIs outside the new isolated C17 module.
- No real-world combat instructions, attack simulation, device access, network access, or privileged effects.
- No claim that all Reaper code or the reference runtime has been migrated away from Python.
