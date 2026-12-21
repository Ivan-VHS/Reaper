# NEXT-10 — Reaper Studio native experience

**Task:** native shell and UI modernization  
**Primary workstream:** Language Engineering  
**Implementation path:** C17 shell contract + Win32 desktop host  
**Outcome:** deliver a genuine native host without overstating native compiler coverage.

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect Studio prototype, repository contracts, current Tk host, CMake and native policy modules | Repository tree, AGENTS.md, design tokens, shell module and desktop host inspected | Remote checkout unavailable locally; use repository API for source-of-truth inspection | High | Verified |
| 2 | Define capability boundary between shell, reference runtime and partial C17 compiler | No UI action may claim a backend that does not exist; source execution remains explicitly labelled reference runtime | Native compiler coverage is partial; keep it out of arbitrary module execution | High | Verified |
| 3 | Add C17 command catalogue and page/action/capability/confirmation policy | C tests cover allowed and denied calls, invalid enums and confirmation gates | Preserve studio/experience_shell.rpr vocabulary and capability model | High | Implemented; awaiting repository CI |
| 4 | Add shared responsive pane plan and stale worker result gate | C tests cover narrow/medium/wide thresholds and revision mismatch | Reuse reaper_ui_extent rather than duplicating breakpoint math | High | Implemented; awaiting repository CI |
| 5 | Add a Win32-native desktop shell with file, editor, inspector, output and status controls | Windows target compiles; application uses native controls and common file dialogs | Only Windows host is included in this slice; existing Tk host remains fallback | Medium | Implemented; Windows CI required |
| 6 | Wire real file open/save and native editor undo/redo | UTF-8 validation, bounded 16 MiB reads, flushed temporary file replacement, edit history | Filesystem semantics and Rich Edit behavior need Windows runner evidence | Medium | Implemented; Windows CI required |
| 7 | Wire native shell to real Reaper static check and VM run processes | Full parse/type diagnostics, child output and exit code are displayed; Run requires explicit confirmation | Requires Python package/runtime on PATH or REAPER_PYTHON | High | Implemented; integration CI required |
| 8 | Add focused C17 tests, native formatter coverage and Windows CI build gate | native-studio-shell-contract covers policy, breakpoints, stale results and token-aware formatting; Windows target builds under the desktop workflow | No local Windows compiler/runtime in this environment | High | Prepared; CI required |
| 9 | Port remaining prototype workbenches against existing Studio contracts | DAP, project index, formatter, canvas and audit each have real service/API tests | Broad feature set must be split into independently verifiable vertical slices | Medium | Predicted |
| 10 | Complete parity review and decide when native host can replace Tk fallback | Platform, accessibility, high-DPI, long-file, runtime and release artifact tests pass | Keep fallback until all critical user workflows have demonstrated parity | Medium | Predicted |

## Known / inferred / unknown

**Known:** The repository contains a substantial Tk desktop host, Reaper parser/interpreter, type checker, runtime debugger, DAP server, native C17 compiler slices, shared UI geometry, command ranking and Studio policy modules. The compiler does not yet execute the entire Reaper language natively.

**Inferred:** A Win32 host is a practical first native platform because the existing release workflow already builds Windows Studio artifacts. Reusing the Python reference runtime gives real language behavior without asserting backend parity.

**Unknown:** Windows CI result for the new Win32 target, runtime installation layout on end-user machines, Rich Edit behavior across supported Windows versions and performance on very large source files.

## Execution evidence

This task is developed on a focused branch and submitted for review. Main remains protected. The final report must cite actual C test output and CI results separately; no Windows build or end-to-end user runtime verification is claimed until observed on a Windows runner.
