# NEXT-10: Jora application completeness engine

## Outcome

Extend the existing Reaper-first Jora factory with evidence-based application completeness auditing and narrowly scoped repair of deterministic generator-owned artifacts. Preserve the current scaffold-only boundary: no generated application is promoted to executable, installable, or production-ready without real implementation and target evidence.

## Known / Inferred / Unknown

- **Known:** Jora composes versioned application manifests, dependency graphs, Reaper source scaffolds, locale dictionaries and graph diagrams. Its component catalogue is still specification-only; generated packages set `installable=false`.
- **Known:** Reaper owns composition and generation; DAK owns the desktop/store and future package lifecycle.
- **Inferred:** A project manifest can serve as the canonical input for deterministic regeneration of generator-owned files.
- **Unknown:** No existing versioned Jora requirements/acceptance-evidence contract was found. Runtime and target verification providers are not uniformly available.

## Rolling stages

| # | Stage / deliverable | Dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Define bounded quality-report and requirements contracts | Repository audit | Strict schema/version validation and limits | Avoid conflicting with current manifest | High | Ready |
| 2 | Implement package inventory and path-safety audit | 1 | Symlinks, traversal, oversized files and malformed manifests are rejected | Use read-only project traversal | High | Predicted |
| 3 | Compute expected generator-owned artifacts | 1–2 | Deterministic expected path/content set from the canonical manifest | Missing canonical manifest blocks repair | High | Predicted |
| 4 | Add requirements-to-evidence traceability | 1–2 | Unknown IDs/paths rejected; evidence presence never impersonates test execution | Keep manual/platform gates explicitly unverified | High | Predicted |
| 5 | Add read-only `jora audit` command | 2–4 | Stable JSON report separates structural completeness, functional readiness and release readiness | Preserve existing CLI behavior | High | Predicted |
| 6 | Add dry-run `jora repair` planner | 3–5 | Only missing deterministic files are proposed | Corrupt/existing files remain untouched | High | Predicted |
| 7 | Add opt-in exclusive-create repair | 6 | `--apply` creates only missing known artifacts; no overwrite or execution | Handle races and symlink parents | Medium | Predicted |
| 8 | Add positive, negative, boundary and deterministic tests | 2–7 | Unit suite covers inventory, audit, requirements, dry-run and repair | Run focused tests in CI if local runtime unavailable | High | Predicted |
| 9 | Document maturity model, CLI, report and limits | 5–8 | Docs state what can/cannot be auto-filled | No false “complete app” claim | High | Predicted |
| 10 | CI integration and final review | 8–9 | Focused workflow/test results and reviewed diff | CI permissions or dependency limits | Medium | Predicted |

## Non-goals and invariants

- Do not invent domain behavior, user interfaces, tests, or runtime adapters.
- Do not execute generated source, imported code, build scripts, or applications during audit/repair.
- Do not install, publish, sign, launch, or grant filesystem/network/device privileges.
- Never overwrite an existing artifact; ambiguous or modified artifacts require review.
- A structurally complete scaffold is not a functionally complete application.
- A test report file's existence is not proof that a test passed. Only supported, attributable verification evidence can close a gate.

## Execution log

- Repository reconnaissance completed against current Reaper main and DAK's Reaper federation copy.
## Execution log

- Added `reaper/jora_quality.py` with bounded project inventory, strict application-manifest validation, requirements parsing, static Reaper checks, structural/functional/release status separation and deterministic repair planning.
- Routed `reaper jora audit` and `reaper jora repair` through the existing Jora CLI.
- Added the versioned requirements schema, example contract, focused unit tests and user documentation.
- Added draft PR [#610](https://github.com/Ivan-VHS/Reaper/pull/610). GitHub Actions checks have been created and were queued at the last inspection; the suite has not yet been observed to pass.
- **Verified in repository state:** all expected paths and commits are present on the feature branch. **Not yet verified:** Python unit execution, CI completion and cross-platform behavior.
- **Next ready stages:** inspect CI failures, fix them, rerun the focused and full suites, then review the implementation and update the DAK checkout pin/federation only after the Reaper change is accepted.

- Hardened the audit against non-canonical component metadata, forged maturity/installability claims, unknown requirement-component links and unsafe generated string values.
- Added deterministic generated-artifact drift detection: modified files are reported as conflicts and are never auto-overwritten; missing files remain independently repairable. VCS metadata directories are excluded from the project file quota.
- Tightened the readiness rule so structural completeness and artifact integrity are prerequisites for functional readiness.
- Latest feature commit: `bc819ef6be56014e67052dbd28bb65f044b71bf5`. GitHub created a fresh 30-check run for that revision; at the last inspection all 30 checks were pending. No pass claim is made yet.
