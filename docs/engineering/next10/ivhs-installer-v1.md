# IVHS-Installer v1 — NEXT-10 forecast

**Owner:** Ivan-VHS/Reaper  
**Branch:** feature/ivhs-installer-v1  
**Primary stream:** Domain & Integration Engineering  
**Outcome:** A safe cross-platform coordinator for discovering first-party application releases, selecting host-compatible packages, verifying downloads and installing/rolling back user-space applications.

## Known / Inferred / Unknown

### Known
- Reaper owns general application policy and cross-repository orchestration; its current host runtime is a Python 3.10+ reference runtime.
- The repository declares C17 and builds native modules and tests through CMake.
- Reaper, Pytyliki, OPlague, VentuSample and Kaskad publish preview releases without assets in the inspected release list. Ynifed, MEMENTO and SAM had no releases in that list.
- First-party desktop READMEs document Windows x64 packages for Reaper Studio, Pytyliki Workbench, OPlague Workbench, VentuSample, Kaskad Workbench, Ynifed Workbench and MEMENTO RIFT Workbench.
- DAK owns operating-system installation, trust, approval and recovery adapters. IVHS-Installer must not bypass those boundaries.

### Inferred
- A portable archive installer can provide a common user-space workflow across supported hosts without requiring administrator privileges.
- OS-specific packages can be added by registering target selectors and trusted native adapters; a universal installer binary is not realistic across distinct executable formats and ABIs.
- GitHub Releases API asset digests can be used when present; absent digest metadata must fail closed.

### Unknown
- Which release assets will actually be published, whether they will expose SHA-256 digests, and which OS/architecture builds will pass each project's release gates.
- Which native package-manager adapters DAK will expose through a stable versioned ABI.
- Whether the complete Reaper effects/runtime layer will eventually replace the current Python host compatibility adapter.

## Rolling ten-stage horizon

| # | Stage / outcome | Dependency | Evidence / acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|---|
| 1 | Inspect repository ownership, package/release conventions and current artifacts | None | AGENTS, architecture, build/test configuration and release metadata reviewed | Incomplete GitHub index; use direct repository files and API | High | Verified |
| 2 | Freeze package, catalog, host-profile and install-state contracts | 1 | Versioned schemas, bounded fields, trust/digest rules and target matching | Existing app metadata varies; keep catalog additive | High | Implemented; CI pending |
| 3 | Implement a real C17 host/architecture probe | 2 | CMake target plus ABI and JSON CLI tests | Toolchains expose architecture macros differently; unknown must be explicit | High | Implemented; CI pending |
| 4 | Implement Reaper-owned catalog validation and deterministic dependency planning | 2 | Positive, invalid-ID, missing-dependency and cycle tests | Current host I/O remains compatibility-bound; expose stable service API | High | Implemented; CI pending |
| 5 | Implement GitHub Releases discovery and artifact selection | 2, 4 | Stable/prerelease rules, target selector, HTTPS allowlist and digest-required behavior covered by regression tests | Current releases have no binary assets; return unavailable states | High | Implemented; CI pending |
| 6 | Implement bounded download, digest verification and safe archive extraction | 5 | ZIP traversal, symlink, size, checksum and digest rejection tests | Archive edge cases; reject unsupported formats instead of guessing | High | Implemented; CI pending |
| 7 | Implement atomic user-space install state, upgrade and rollback | 6 | Same-volume staging, version history and rollback regression coverage | Cross-volume rename; keep staging and target under same install root | High | Implemented; CI pending |
| 8 | Integrate CLI, wheel entry point, native host probe and CMake tests | 3–7 | CLI, package-data, unittest discovery and CTest integration | Native probe is a separately built executable; Python host fallback is explicit | Medium | Implemented; CI pending |
| 9 | Document platform matrix, trust model, app catalog maturity and publisher onboarding | 2–8 | Architecture, trust model, commands and current artifact gaps documented | Package publication is owned by each application release workflow | High | Documented |
| 10 | Review complete diff, run narrow/full checks and open a reviewable PR | 3–9 | Reviewable draft PR #897; current CI results and independent review pending | CI or protected-branch policy may block merge; do not bypass | High | PR open; checks pending |

## Execution record

- Repository reconnaissance completed; branch created from protected main.
- No app release asset was found in the inspected current release records. Installer code must surface this as an unavailable package, not silently install source or execute downloaded code.
- Implemented in the feature branch: package schema/catalog, Reaper CLI bootstrap adapter, C17 host probe, release selection, SHA-256 gate, bounded archive extraction, per-user install/upgrade/rollback, regression tests, CMake/CI integration and documentation.

## Acceptance boundaries

- Default installation is user-space and does not elevate privileges.
- Only HTTPS assets from the catalog's exact GitHub repository release endpoint are accepted.
- SHA-256 digest is mandatory before extraction.
- Only supported regular files and directories are extracted; symlinks, hardlinks, devices, absolute paths and traversal entries are rejected.
- Downloads, archive entry counts, individual sizes and total unpacked size are bounded.
- Installation is staged and atomically promoted; existing versions remain available for rollback.
- Unknown targets and native package formats without a registered adapter are denied.
- A catalog entry or successful plan is not evidence that a project has a published compatible installer artifact.
