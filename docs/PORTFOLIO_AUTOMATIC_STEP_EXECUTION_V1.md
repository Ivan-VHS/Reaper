# Portfolio Roadmap and Automatic Step Realization

**Task:** 2027-01-01-portfolio-roadmap-auto-realization  
**Coordinator:** Reaper  
**Scope:** all 13 live repositories in the Ivan-VHS portfolio  
**Status:** portfolio roadmaps and the first Reaper policy-controller slice are being introduced; product stages remain planned until separately implemented and verified.

## 1. Portfolio structure

The canonical narrative source is docs/MASTER_ROADMAP_2027.md. The machine-readable portfolio projection is portfolio-roadmap.v1.json. Each repository receives docs/PORTFOLIO_ROADMAP_2027.md, .portfolio/task.json and a role-specific portfolio-integration-contract.v1.schema.json; the project-local roadmaps are subordinate views, not competing master plans. Reaper additionally defines portfolio-step-envelope.v1.schema.json for bounded dispatch requests. Reaper owns the central portfolio-work-order.json. The existing automation-roadmap.v1.json and NEXT10_DEVELOPMENT_FORECAST.md are preserved as detailed subcatalogue/procedure sources and are indexed by docs/MASTER_ROADMAP_2027.md. This master is the only combined portfolio priority register.

| Repository | Authoritative responsibility |
|---|---|
| Pytyliki | C11 systems diagnostics, hardware discovery and bounded measurements |
| Reaper | Language/toolchain policy, roadmap controller and cross-repository gates |
| OPlague | Windows device/driver package evidence and authorized management |
| VentuSample | Exclusive audio generation, DSP, sample packs and audio output |
| DAK | OS kernel/platform, DABI64, services, device boundaries and Mora |
| Kaskad | Mathematical research, KASKAD-UCT, theory bridges and evidence provenance |
| SAM | GitHub review policy, merge queue, delivery receipts and remote reconciliation |
| Kungen | Curriculum, methodology, handbook provenance and safeguarding |
| Potreby | Independent fighting game, gameplay/content, assets and balance |
| DIND | Video/animation production planning, shot/job graphs and render QC |
| Noi | Offline media playback, frame inspection and look-development |
| Builder-UPT | Toolchain discovery, guarded builds/tests, artifact verification and packaging |
| HopeYouRise | Reusable C17 game engine and deterministic runtime primitives |

Audio stays in VentuSample. HopeYouRise remains a reusable engine and Potreby a separate game. DAK owns the OS. Reaper owns policy and workflow, not the kernel or media/device actuators.

## 2. Global roadmap

| Stage | Outcome | Main owners | Acceptance gate |
|---|---|---|---|
| P0 | Inventory and truth baseline | Reaper | 13 source-backed roles, baselines and test entry points |
| P1 | Versioned portfolio contracts | Reaper, Kaskad, SAM | Matching task records, roadmaps, adapters and evidence |
| P2 | Language, OS and systems foundations | Reaper, Pytyliki, DAK, OPlague | Reproducible compiler, ABI, boot/service and device-evidence tests |
| P3 | Engine and game integration | HopeYouRise, Potreby, DAK, Reaper | Deterministic parity and host-session verification |
| P4 | Audio and media pipeline | VentuSample, DIND, Noi | Reproducible media outputs, provenance and QC receipts |
| P5 | Evidence and delivery | Kaskad, Kungen, SAM, Builder-UPT | Correct evidence classes and revision-bound build/PR receipts |
| P6 | Quality and security hardening | All repositories through their owners | Focused tests, fuzz/sanitizer, accessibility and resource evidence |
| P7 | Qualified delivery and release | SAM, Builder-UPT, Reaper | Human/repository release gates, target qualification and rollback records |

Stages are dependency ordered, not calendar promises. Each repository roadmap contains its own project-specific work breakdown and acceptance criteria.

## 3. Reaper execution controller

The pure policy module is automation/portfolio/roadmap_controller.rpr. The companion automation/portfolio/step_executor.rpr validates a candidate and builds a typed dispatch envelope for an approved host adapter; tests/portfolio_roadmap_controller.rpr exercises both modules. The controller evaluates dependency readiness, allowed effect classes, pinned-base/clean-workspace/approval/idempotency/retry admission, state transitions, reforecast triggers, receipt completeness and the 13-repository completion gate. The executor emits no command for main, an unapproved mutation, an unsafe path, a duplicate receipt, or an unbounded request.

### Automatic realization loop

1. Observe repository state, canonical docs, Library evidence, CI and active revisions.
2. Generate the rolling NEXT-10 forecast with Known / Inferred / Unknown, dependencies, confidence and acceptance evidence.
3. Select only a ready step whose prerequisites and acceptance contract are satisfied.
4. Ask the Reaper controller whether the effect is admissible.
5. Dispatch through an explicitly granted host adapter on a feature branch pinned to a base SHA.
6. Use Builder-UPT for bounded local builds/tests and artifact checks.
7. Use SAM for PR evidence, delivery and remote-state reconciliation.
8. Record changed paths, base/head SHA, commands, exit codes and evidence digest in an idempotent receipt.
9. Re-run acceptance checks; missing or stale evidence cannot verify a step.
10. Recalculate NEXT-10 after every verified, failed or blocked stage.

### Execution boundary

Reaper project policy denies network, process, device, native and unsafe effects. The .rpr controller is deliberately deterministic policy, not a hidden shell or GitHub client. automation/portfolio/host-adapter-contract.v1.json defines the request/receipt contract. Builder-UPT and SAM are the designated actuators; their permissions, timeouts, reviews and audit controls remain authoritative.

The host contract does not claim that a remote runner, credential or CI integration is already installed. Full automatic execution becomes operational only as approved adapters implement this contract and their receipts pass the portfolio gate.

## 4. Step states and evidence

- predicted: candidate in the rolling forecast, not selected.
- ready: dependencies and acceptance contract are verified.
- in_progress: a bounded adapter has started execution.
- implemented: the artifact exists but evidence or the global gate is incomplete.
- verified: implementation and acceptance evidence pass on the exact revision.
- blocked: a concrete prerequisite/check prevents safe continuation.
- superseded: later evidence invalidated the old forecast item.

A receipt identifies task, stage and repository; pins base/head revisions; lists changed paths; records actual commands and exit codes; and binds evidence to a digest. Replaying an idempotency key must not duplicate a non-idempotent effect.

## 5. Safety and change control

- Source changes target feature branches only; no direct writes to main.
- Required checks, reviews and branch protection are never bypassed.
- A PR is not called merged until SAM re-reads the remote PR and exact head SHA.
- Build steps require pinned inputs, timeout, output ceiling and workspace checks.
- Non-idempotent retries require verified reset/rollback.
- Merge, production deployment, release, publication, driver installation, firmware flashing, secret rotation, device writes, kernel mutation and destructive cleanup are outside controller authorization.
- No boot, GPU, hardware, audio, render or release claim without target evidence.

## 6. Verification

Run from the Reaper repository root:

    reaper tests/portfolio_roadmap_controller.rpr
    reaper-c tools/portfolio_work_order_gate.rpr

The first command runs policy conformance. The second validates local/remote records against the exact 13-repository matrix. Remote completion remains blocked until each repository has its matching task record and deliverables on main; a branch-only PR is not treated as merged.

## 7. First execution order

1. Review and merge per-repository roadmap/task-record adoption PRs after local checks.
2. Reconcile all 13 local records on main and run the central portfolio gate.
3. Implement the host-adapter contract in Builder-UPT and SAM with revision-bound receipts.
4. Connect the controller to those approved adapters and run a dry-run/preview matrix.
5. Execute the first dependency-ready vertical slice and continuously reforecast NEXT-10.

## 8. Definition of complete

Portfolio adoption requires 13 matching task records, meaningful roadmap artifacts, resolvable local paths, passing relevant CI and a passing Reaper global gate. Product stages require implementation and reproducible evidence; this roadmap alone is not a product-readiness claim.