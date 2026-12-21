# IVHS Ecosystem — Competitive Readiness Program

**Baseline date:** 2026-12-15  
**Scope:** Reaper, Pytyliki, OPlague, VentuSample, DAK, Kaskad, Ynifed, MEMENTO, SAM and Kungen.

This is the cross-repository execution plan derived from current product boundaries, README implementation notes and open GitHub work. It is not a release-status claim. A proposal, contract, design preview or open pull request is not a shipped feature.

## Strategic objective

Move the ecosystem from architecture-rich early products to dependable, independently installable applications. The primary unit of progress is a user completing a real task on a clean machine—not the number of modules, languages, specifications or repositories.

## Portfolio ownership

| Repository | Product / responsibility | Next proof of value |
|---|---|---|
| Reaper | Language, toolchain, Studio, HopeYouRise | One project builds, checks, runs and debugs through a consistent semantic service; graphics capability is independently qualified |
| Pytyliki | Hardware characterization and performance evidence | A user captures, repeats and compares valid measurements with provenance |
| OPlague | Read-only device and driver-package intelligence | A user inspects an untrusted package and receives bounded, source-attributed evidence without system mutation |
| VentuSample | Audio generation, DSP and production assets | A user creates, edits, saves, reopens and exports a reproducible sample pack |
| DAK | Kernel foundation and Mora desktop shell | A documented boot target is reproduced on named hardware/emulator; host shell is not confused with native OS session |
| Kaskad | K3 mathematical research and computation | A user computes exact finite values and traces every research claim to the correct evidence status |
| Ynifed | Local-first decision and evidence ledger | A user captures, revises, links, exports and restores a decision without losing audit history |
| MEMENTO | RIFT tasks, memos, alerts and Capsule persistence | A record survives restart, migration, backup and restore; notification projection is distinguished from delivery |
| SAM | Policy-first merge control plane | A captured PR snapshot produces an explainable fail-closed decision and a safe, observed auto-merge request |
| Kungen | Authorial karate curriculum and digital handbook | A learner finds a safe learning path and distinguishes sourced material from authored hypotheses |

## Shared release qualification

Every product release must satisfy the following gates. A gate may be marked not applicable only with a written reason.

### Gate A — User value
- Name one primary user and one job-to-be-done.
- Document the shortest successful workflow from first launch to saved/exported result.
- Test that workflow with a clean profile and no developer-only files.
- Provide a useful empty state, failure state and recovery route.

### Gate B — Correctness
- Positive and negative tests cover the advertised feature boundary.
- Inputs are validated and resource limits are explicit.
- Persisted data survives restart and schema migration.
- Results carry provenance appropriate to the product domain.
- Unsupported behavior fails clearly instead of silently degrading.

### Gate C — Trust and safety
- Privileged operations require explicit authorization and narrow typed interfaces.
- Untrusted files, packages and imported records are parsed with bounded resources.
- Offline, stale, partial and unknown states are visible to the user.
- No mock, preview, proposal or reference implementation is labelled as production capability.

### Gate D — Delivery
- Versioned release artifact is built from a tagged source revision.
- Checksums and release notes are published.
- Installation and uninstall are tested on a clean supported environment.
- Upgrade, interrupted upgrade and rollback/recovery behavior are qualified.
- Supported OS, architecture and runtime dependencies are explicit.

### Gate E — Supportability
- Logs and diagnostics identify the failing subsystem without exposing secrets.
- User-facing errors include a next action.
- Known limitations and compatibility matrix are updated.
- A minimal reproducible example and issue-report template are available.

## Portfolio sequence

### Wave 1 — Establish trustworthy delivery
1. Finish and review the IVHS v1 release contract already represented by open repository PRs; do not duplicate or bypass them.
2. Verify artifact naming, checksums, source revision, release notes and clean-install instructions in every repository.
3. Qualify the IVHS-Installer and package-manager flow in Reaper as a separate user-facing deliverable.
4. Test upgrade, uninstall and recovery before declaring the shared installer production-ready.

**Exit condition:** each app has at least one reproducible, correctly labelled release artifact or an explicit experimental/not-yet-distributed status.

### Wave 2 — Close the primary workflow
1. Reaper: edit → diagnose → run → debug.
2. VentuSample: create → chop/process → save → reopen → export.
3. Pytyliki: profile → run bounded suite → repeat → compare → export evidence.
4. OPlague: inventory → inspect package → match identifiers → review evidence.
5. Kaskad: parse → calculate → run finite experiment → classify evidence → publish.
6. Ynifed/MEMENTO: create → revise → persist → export/backup → restore.
7. SAM: ingest snapshot → explain decision → simulate → request host auto-merge → observe outcome.
8. Kungen: navigate curriculum → inspect technique → identify prerequisites and safety boundaries.
9. DAK: reproduce boot evidence separately from host desktop/browser/PWA previews.

**Exit condition:** each workflow passes an automated smoke test and a documented manual acceptance test.

### Wave 3 — Prove reliability and differentiation
- Publish repeatable performance and compatibility baselines, including machine, OS, build, workload and variance.
- Compare only equivalent workflows and data sets.
- Add recovery, cancellation, stale-data and partial-failure tests.
- Run a small usability review with people who did not build the products.
- Prioritize defects found in those tests over adding new subsystems.

## Dependency and integration rules

- Reaper owns general language/compiler semantics and versioned developer-tool contracts.
- DAK owns kernel, native ABI and privileged system mechanisms.
- Pytyliki owns hardware characterization; it does not tune hardware or provide hidden privileged behavior.
- OPlague owns its bounded device/driver inspection and explicitly authorized lifecycle boundaries.
- VentuSample is the only audio/DSP owner.
- Kaskad owns mathematical claims, exact K3 semantics and proof/evidence status.
- Ynifed owns decision records and evidence links; MEMENTO owns tasks, memos and alerts.
- SAM owns merge eligibility and safe auto-merge requests; the Git hosting provider remains authoritative for final merge.
- Kungen owns curriculum content and its pedagogical/safety boundaries.

Cross-repository integration uses versioned schemas, explicit ownership, compatibility tests and documented failure behavior. Do not share private implementation details through direct imports merely to reduce short-term code duplication.

## Measurement dashboard

Capture a baseline for each metric before setting numeric targets:
- clean-install success / attempted installs;
- first-run task completion / attempted first runs;
- primary workflow pass rate;
- restore success / restore attempts;
- supported platform and hardware coverage;
- crash and unrecovered-error rate;
- release artifact verification rate;
- support issues per active release;
- median time from reported defect to verified fix.

A metric without a reproducible collection method is a note, not a KPI. Never publish fabricated or inferred user counts, uptime, performance wins or compatibility coverage.

## Pull-request discipline

- Work from a branch and open a reviewable PR.
- Do not merge merely because a branch was pushed.
- Do not change branch protections, required checks or release permissions as a shortcut.
- Preserve existing open PR work; extend or supersede it only after reviewing its diff and status.
- Attach test commands and actual results; label unrun tests explicitly.
- Treat generated documentation as a contract only when implementation and tests support it.

## 30 / 60 / 90-day operating cadence

| Window | Outcome |
|---|---|
| First 30 days | Release qualification and primary workflow definitions for all ten products; remove misleading capability claims |
| 31–60 days | Close clean-install, persistence/recovery and main workflow gaps in the four most actionable products |
| 61–90 days | Broaden compatibility, performance evidence and external usability validation; re-rank by observed failures |

These are sequencing windows, not promises that every product reaches commercial maturity within 90 days.
