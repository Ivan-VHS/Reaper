# NEXT-10 — Compass Navigation System v1

**Task:** implement the 45-part compass system inside Reaper.  
**Primary workstream:** Language Engineering.  
**Branch:** feat/compass-navigation-v1.

## Known / Inferred / Unknown

- **Known:** Reaper owns language semantics, product policy and orchestration; C17 is the repository's native implementation-anchor language; Python is an existing reference-runtime/host compatibility surface.
- **Known:** the build uses CMake/C17 and the project package list is explicit.
- **Inferred:** a useful first delivery is a host-fed navigation model plus pure Reaper functions and bounded C geometry; this avoids pretending a physical sensor driver exists.
- **Unknown:** no physical magnetometer, inclinometer, compass capsule or test fixture is attached to this task. Real sensor orientation, calibration coefficients and environmental ratings remain host/device-specific.

## Ten-stage rolling forecast

| # | Outcome | Dependency / acceptance gate | Risk and contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Inspect Reaper ownership, build and tests | Read AGENTS, workstream/language profiles, architecture, CMake, package and test conventions | Repository layout may have shifted; re-fetch the branch head before writing | High | Verified |
| 2 | Freeze component numbering and coordinate contract | Exactly 45 stable component entries across 5 families; define bearing, declination and map units | Ambiguous sign conventions; encode them in docs and tests | High | Verified |
| 3 | Implement 45 host component types and one composition root | Python imports, registry count, unique IDs and assembly count equal 45 | Component catalog could become decorative; each component exposes an operational method and composition exposes all instances | High | In progress |
| 4 | Implement a meaningful bounded C17 compass core | Four numeric functions; invalid inputs leave outputs unchanged; zero vector rejected | Numerical boundary/angle wrap bugs; boundary tests and C17 warnings | High | In progress |
| 5 | Implement source-level Reaper navigation contracts | .rpr module checks and executes through reference runtime with deterministic output | Existing grammar may constrain the example; keep the module within supported syntax | Medium | In progress |
| 6 | Integrate package, CMake targets and install surface | Editable install includes reaper.compass; CMake builds library and CTest target | Explicit package/install lists can omit files; inspect built artifact and install manifest | High | Predicted |
| 7 | Add positive, negative, edge and assembly regression tests | Python tests plus C17 test executable cover registry, correction, lock, map scale and invalid vectors | Runtime import path or CMake assertions may differ; run narrow checks and repair | High | Predicted |
| 8 | Run compiler, unit, CTest and source conformance checks | Record exact commands, exit status and any skipped target | Full suite may be costly; run focused gates first and report suite boundary accurately | Medium | Predicted |
| 9 | Publish design and implementation boundaries | Docs index points to system reference; hardware and certification claims remain explicitly gated | Documentation may overstate device support; cross-check claims against executable API | High | Predicted |
| 10 | Review diff and open a focused PR | Branch contains only compass system, tests, docs and integration; CI evidence attached | Branch can move during work; use expected-SHA ref update and inspect head before PR | High | Predicted |

## Execution record

- Branch created from main.
- Repository inspection and component/coordinate plan completed.
- Implementation and test outcomes are updated here after the focused verification pass.
