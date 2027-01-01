# Portfolio NEXT-10 Forecast — 2027-01-01

**Task:** 2027-01-01-portfolio-roadmap-auto-realization  
**Coordinator:** Reaper  
**Forecast mode:** rolling / evidence-gated  
**Snapshot:** 2027-01-01  
**Canonical portfolio roadmap:** docs/MASTER_ROADMAP_2027.md  
**Rule:** a forecast item is not a completed task. This file is only the current rolling horizon; portfolio priorities and project ownership are governed by docs/MASTER_ROADMAP_2027.md. Recompute this list after each verified, failed, blocked or superseded result.

## State model

- **Known:** directly observed in repository files, CI or a commit/PR.
- **Inferred:** dependency/order derived from architecture; verify before execution.
- **Unknown:** a fact that needs a check; do not silently assume it.
- **Ready:** dependencies, source revision, adapter and acceptance contract are verified.
- **Blocked:** a concrete dependency, failed check, permission or missing adapter prevents dispatch.

## NEXT-10

| # | Step | State | Depends on | Acceptance evidence |
|---:|---|---|---|---|
| 1 | Reconcile current head SHA and CI for the 12 product-roadmap PRs; classify queued, passed, failed and startup-failure checks | in_progress | — | Current PR head SHA plus check conclusion and run link for every repository |
| 2 | Resolve actionable local CI failures without weakening project gates; keep opaque workflow-startup failures unresolved until logs exist | blocked | 1 | Failure root cause, focused fix, regression test and fresh successful run |
| 3 | Review and merge the 12 product roadmap PRs only after their own required checks and review policy pass | blocked | 1, 2 | Merged PR metadata, merge commit SHA and remote main contents |
| 4 | Verify each repository task record, roadmap and role-specific contract schema on main; reconcile all 13 rows | blocked | 3 | Exact remote file/path checks and matching task IDs |
| 5 | Run Reaper policy conformance and the central 13-repository gate; promote Reaper PR from draft only after both are green | blocked | 4 | reaper-c tests/portfolio_roadmap_controller.rpr and reaper-c tools/portfolio_work_order_gate.rpr pass on exact PR head |
| 6 | Implement Builder-UPT host adapter for read/test/approved feature-branch writes using the Reaper dispatch envelope | predicted | 5 | Bounded argv execution, pinned base SHA, time/output limits, idempotency and revision-bound receipt |
| 7 | Implement SAM host adapter for PR creation/review evidence and remote reconciliation; keep merge a separate protected action | predicted | 5 | Exact PR/head SHA/check/review receipt; stale-head and duplicate-request tests |
| 8 | Connect Reaper step executor to the approved Builder-UPT and SAM interfaces and run a non-mutating dry-run | predicted | 6, 7 | Valid envelope/receipt round-trip, denied unsafe effects, no source write during dry-run |
| 9 | Execute the first systems slice: Pytyliki bounded diagnostics ↔ DAK ABI/boot evidence ↔ OPlague device-evidence contract | predicted | 8 | Contract conformance, boundary tests and target-qualified evidence; no hardware write or driver install |
| 10 | Execute the first game/media slice: HopeYouRise ↔ Potreby adapter, then VentuSample audio events ↔ DIND/Noi handoff | predicted | 8 | Deterministic engine/game evidence and separate audio/render/review receipts; no duplicate audio runtime |

## Observed blockers at snapshot

- VentuSample PR #808: workflow Native DSP and Qt validation concluded failure; GitHub returned zero jobs, so no diagnostic log was available.
- Kaskad PR #666: workflow Kaskad Research Site and Corpus Release concluded startup_failure; GitHub returned zero jobs, so no job log was available.
- Potreby PR #204: no PR-associated workflow run was returned in the observed query; its effective required-check policy needs direct confirmation.
- Reaper PR #1522: intentionally draft while the central gate requires the other 12 repositories' adoption records and deliverables on main.

Do not relabel these states as success without fresh evidence.

## Reforecast rule

1. Record observed base/head SHA, changed paths, command, exit code and evidence digest.
2. Update status to verified, implemented, blocked or superseded.
3. Invalidate downstream forecasts when inputs or dependencies changed.
4. Select only the next dependency-ready step.
5. Preserve proven failure causes and create a focused fix/regression task.

Reaper remains policy-only. Builder-UPT performs approved bounded local build/test/source operations; SAM performs GitHub delivery and remote reconciliation. Deployment, publication, merge, driver/firmware installation, secret rotation and destructive cleanup are not admitted by this forecast.