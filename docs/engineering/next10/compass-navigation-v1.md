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
| 3 | Implement 45 host component types and one composition root | Registry numbers 1–45; group counts 10/10/10/8/7; assembly map covers every registered name | Component catalog could become decorative; each model has behavior and all instances are composed | High | In progress |
| 4 | Implement a meaningful bounded C17 compass core | Four numeric functions; invalid inputs leave outputs unchanged; zero vector rejected; strict C17 compile and native test | Numerical boundary/angle wrap bugs; boundary tests and C17 warnings | High | Verified |
| 5 | Implement source-level Reaper navigation contracts | .rpr module exports normalization, course error and map scale; reference-runtime execution fixture exists | Runtime grammar/module resolution still needs the project runner to execute the fixture | Medium | In progress |
| 6 | Integrate package, CMake targets and install surface | pyproject package list, CMake library/test/install and public include are updated | Full CMake configure/install remains CI-pending | High | In progress |
| 7 | Add positive, negative, edge and assembly regression tests | Python tests plus C17 test executable cover registry, correction, lock, map scale and invalid vectors | Python runtime and conformance test execution remains pending | High | In progress |
| 8 | Run compiler, unit, CTest and source conformance checks | Focused C17 compile/test executed locally; GitHub Actions workflow IDs recorded | Python matrix, repository CMake/CTest and .rpr execution are still queued | Medium | In progress |
| 9 | Publish design and implementation boundaries | System reference, root README and documentation index link to the feature; host/device limits explicit | Check claims against actual host-fed API; no physical driver is included | High | Verified |
| 10 | Review diff and open a focused PR | PR #964 is open, targets main, branch head uses fast-forward update and diff is isolated | Wait for CI evidence and review feedback before considering merge | High | In progress |

## Execution record

- Branch created from main.
- Repository inspection and component/coordinate plan completed.
- Implementation and test outcomes are updated here after the focused verification pass.
