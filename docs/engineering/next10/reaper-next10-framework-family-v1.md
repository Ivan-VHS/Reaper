# Next10 framework family — rolling development forecast

**Task:** `reaper-next10-framework-family-v1`  
**Repository:** `Ivan-VHS/Reaper`  
**Primary workstream:** Language Engineering  
**Outcome:** Add ten independent Reaper-source policy frameworks with a public facade, source-level conformance and a bounded native discovery registry.

## Known / Inferred / Unknown

- **Known:** Reaper's Python reference runtime is the behavioral reference; `frameworks/family.rpr` and `stdlib/frameworks.rpr` already expose an original ten-framework family; native C17 is a partial toolchain surface.
- **Inferred:** The new names are intended as a second independent family, not replacements for existing module names.
- **Unknown:** Exact-head CI and runtime support for all new nested import paths must be confirmed after the branch is pushed.

## Ten-stage horizon

| Stage / outcome | Reason and dependency | Acceptance evidence | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|
| 1. Repository and ownership reconnaissance | Required before changing the framework family | Read AGENTS, architecture, family entrypoints, runtime conventions and build/test integration | Existing family may have a fixed public count; preserve it | High | Verified |
| 2. Assign ten non-overlapping domains and pure contracts | Prevent duplicate ownership and hidden runtime effects | Manifest lists ten unique IDs, modules, domains and APIs | Similar prior modules exist; keep the new family separately namespaced | High | Verified |
| 3. Implement ten Reaper source modules | Source behavior must remain in the canonical language | Each module has a documented contract and bounded pure API | Interpreter syntax/import differences; run the source smoke suite and fix failures | Medium | In progress |
| 4. Add independent family entrypoint and stdlib facade | Applications need stable discovery without changing original API | Exact-name lookup, count and facade imports work | Existing ten-family tests may assume the original shape; do not edit it | High | In progress |
| 5. Add positive, negative and boundary conformance | Framework plans are not complete without executable evidence | One Reaper smoke suite covers all ten APIs and fail-closed cases | Test fixture import roots; use repository Interpreter harness | Medium | Ready |
| 6. Add C17 immutable discovery registry | Repository task policy requires a meaningful native anchor | C API enumerates, looks up and validates the ten metadata records | Keep C metadata-only; no duplicate runtime behavior | High | Ready |
| 7. Integrate native build and regression target | Make native discovery reproducible | CMake builds a static library and CTest checks the catalogue | Toolchain portability; use C17 and warning flags | High | Ready |
| 8. Document APIs, maturity and boundaries | Prevent plans being mistaken for host execution | Framework README, family index and standard-library import docs agree | Keep status explicit; no native-AOT parity claim | High | Ready |
| 9. Validate the branch and inspect exact diff | Required to catch syntax, integration and compatibility issues | Python unittest, native CMake/CTest, diff review and CI results | Local build tools may be unavailable; report any unrun checks | Medium | Predicted |
| 10. Deliver a reviewable PR and refresh the horizon | Main must remain protected and work must be independently reviewable | PR contains all artifacts; checks are visible; no direct main mutation | CI or permission failure; leave a focused branch and report blocker | High | Predicted |

## Execution boundaries

Only source-level deterministic plans and validation are implemented here. No module opens files, sends network requests, loads native code, creates threads, writes devices or starts external processes. Actual execution stays with the existing host/runtime owners and requires their explicit capability contracts.

## Verification record

Commands intended for the branch:

- `python -m unittest tests.test_next10_frameworks -v`
- `cmake -S . -B build`
- `cmake --build build --target reaper-next10-framework-tests`
- `ctest --test-dir build -R native-next10-framework-registry --output-on-failure`

No command is marked successful until its output is observed.
