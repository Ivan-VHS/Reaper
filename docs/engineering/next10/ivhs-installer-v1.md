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
| 2 | Freeze package, catalog, host-profile and install-state contracts | 1 | Versioned schemas, bounded fields, trust/digest rules and target matching | Existing app metadata varies; keep catalog additive | High | Ready |
| 3 | Implement a real C17 host/architecture probe | 2 | CMake target plus ABI, known-host and unknown-target tests | Toolchains expose architecture macros differently; unknown must be explicit | High | Ready |
| 4 | Implement Reaper-owned catalog validation and deterministic dependency planning | 2 | Positive, invalid-ID, missing-dependency, cycle and target-mismatch tests | Current host I/O remains compatibility-bound; expose stable service API | High | Ready |
| 5 | Implement GitHub Releases discovery and artifact selection | 2, 4 | Stable/prerelease rules, target selector, HTTPS allowlist and digest-required behavior tested | Current releases have no binary assets; return unavailable states | High | Ready |
| 6 | Implement bounded download, digest verification and safe archive extraction | 5 | Zip/tar traversal, link, bomb, size and checksum-failure tests | Archive edge cases; reject unsupported formats instead of guessing | High | Ready |
| 7 | Implement atomic user-space install state, upgrade and rollback | 6 | Staging cleanup, version history, current-pointer atomicity and rollback tests | Cross-volume rename; keep staging and target under same install root | High | Ready |
| 8 | Integrate CLI, wheel entry point, native host probe and CMake tests | 3–7 | CLI smoke tests, CTest, Python unittest and wheel content check | Native probe may not ship with wheel initially; Python host fallback is explicit | Medium | Ready |
| 9 | Document platform matrix, trust model, app catalog maturity and publisher onboarding | 2–8 | Commands and limitations match executable behavior; no false availability claims | Package publication is owned by each application release workflow | High | Ready |
| 10 | Review complete diff, run narrow/full checks and open a reviewable PR | 3–9 | Exact commands/results, clean diff, PR linked to branch | CI or protected-branch policy may block merge; do not bypass | High | Ready |

## Execution record

- Repository reconnaissance completed; branch created from protected main.
- No app release asset was found in the inspected current release records. Installer code must surface this as an unavailable package, not silently install source or execute downloaded code.
- Next ready work: freeze the schema and trust boundary, then implement the C17 host probe and Python/Reaper bootstrap adapter.

## Acceptance boundaries

- Default installation is user-space and does not elevate privileges.
- Only HTTPS assets from the catalog's exact GitHub repository release endpoint are accepted.
- SHA-256 digest is mandatory before extraction.
- Only supported regular files and directories are extracted; symlinks, hardlinks, devices, absolute paths and traversal entries are rejected.
- Downloads, archive entry counts, individual sizes and total unpacked size are bounded.
- Installation is staged and atomically promoted; existing versions remain available for rollback.
- Unknown targets and native package formats without a registered adapter are denied.
- A catalog entry or successful plan is not evidence that a project has a published compatible installer artifact.
