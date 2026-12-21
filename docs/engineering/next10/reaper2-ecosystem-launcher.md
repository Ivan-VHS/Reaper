# NEXT-10 — Reaper2 ecosystem launcher

**Task:** reaper2-ecosystem-launcher-v1  
**Branch:** feature/reaper2-ecosystem-launcher  
**Status:** implementation baseline added; verification and CI review remain open.

## Known / Inferred / Unknown

### Known
- Reaper already has a Tkinter desktop IDE and 19 registered first-party JSON tools.
- Pytyliki, OPlague and VentuSample are accessible public repositories.
- Their current preview releases list no binary assets.
- Their repository HEAD commits were observed on 2026-12-15 and pinned in the Reaper2 catalog.
- The existing native package manifest validator requires an external signature callback; package installation itself is not implemented by the system runtime.

### Inferred
- A catalog-first desktop client is the most compatible initial Reaper2 surface.
- Source checkout plus explicit “source installed” status is useful before those repositories publish binary releases.

### Unknown
- Which external projects will publish signed binary artifacts and for which operating systems.
- Whether any pinned repository contains Git LFS objects needed for a complete native build.
- The final native package adapter ABI and the Reaper-language host-effect surface for future process/build integration.

## Rolling ten-stage forecast

| # | Outcome and gate | Status | Confidence / risk |
|---:|---|---|---|
| 1 | Inspect Reaper app registry, desktop host, package contracts and three external repos; record verified commit IDs and release assets | Verified | High; current remote metadata |
| 2 | Define Reaper2 package kinds, source pinning, user data layout and no-execute installation boundary | Verified | High; implemented in the versioned catalog and documentation |
| 3 | Implement catalog validation, dependency ordering, activation registry, per-package atomic checkout, update/remove/verify and CLI | Implemented; tests added | Medium; Git execution mocked, real network installation not run |
| 4 | Implement desktop catalog UI, search, category filtering, selection and background install operations | Implemented; runtime UI not opened | Medium; display server unavailable in the task environment |
| 5 | Add native C17 dependency closure and deterministic topological install plan, with cycle and malformed-input tests | Implemented; build not run | Medium; CMake integration needs CI confirmation |
| 6 | Add Python and C regression tests for idempotency, unknown IDs, cycles, symlinks, duplicate JSON keys, state type/path mismatch, pinned commit mismatch and dirty source protection; compile/run the C17 test from Python CI | Implemented; execution pending | Medium; CI is queued and local checkout unavailable |
| 7 | Register package entry points, bundle catalog data, add CMake test/install targets and document trust boundaries | Implemented | Medium; static diff review required |
| 8 | Run focused Python tests, compile/run the C17 selector and repository CI; repair failures | In progress | Medium; GitHub Actions workflows are queued |
| 9 | Validate Windows/macOS/Linux data paths, Git availability diagnostics and GUI accessibility/keyboard behavior | Predicted | Medium; platform matrix needed |
| 10 | Review PR diff, CI results, package catalog freshness and publish the next ten-stage horizon | Predicted | High after CI evidence |

## Execution notes

The host container could not resolve github.com, so a local clone and local test run were not available. The work is being committed to a focused branch and must be checked by repository CI before merge. No release, deployment or merge is included in this task.
