# ALL-REPOSITORIES / ZERO-N/A
## Binding portfolio execution standard

**Status:** ACTIVE / MANDATORY  
**Portfolio:** `Ivan-VHS`  
**Canonical coordinator:** [Reaper](https://github.com/Ivan-VHS/Reaper)  
**Registry and gate:** [portfolio-work-order.json](https://github.com/Ivan-VHS/Reaper/blob/main/portfolio-work-order.json) · [gate implementation](https://github.com/Ivan-VHS/Reaper/blob/main/tools/portfolio_work_order_gate.py)

## 1. Absolute execution rule

Every user-assigned task must be executed across **all 13 repositories** in the portfolio registry. No repository may be omitted, silently skipped, marked "not applicable", or treated as outside the task.

Each repository must receive a substantive, repository-specific contribution. The form of the contribution must fit the repository's real role: product implementation, consumer adapter, producer contract, schema, integration, regression test, verification harness, build/release tooling, security review, research evidence, documentation, curriculum/content structure, or another concrete artifact that improves that repository's ability to participate in the task.

The contribution must be real and inspectable. A mention in a plan, a copied generic paragraph, a changed timestamp, a branch with no files, an empty stub, or a claim without an artifact does not count.

## 2. One capability owner; thirteen contributions

Keep one authoritative owner for each product capability, API, schema, policy and actuator. Portfolio-wide participation does **not** mean copying the same implementation thirteen times or breaking module boundaries.

For each task:
1. Identify the primary capability owner and the task's user-visible outcome.
2. Create a 13-row portfolio work order, with one distinct contribution for every repository.
3. Assign each repository an action based on its role and actual source tree.
4. Connect contributions through explicit contracts, fixtures, adapters, references or evidence where the domain requires it.
5. Verify each contribution in its owning repository and verify the cross-repository contract in Reaper.
6. Keep the task open until all 13 rows have an artifact and verification evidence.

A supporting contribution must be more than "reviewed" or "considered": it must leave a durable artifact, test, contract, decision record, or reproducible evidence.

## 3. Mandatory artifacts for every task

Every participating repository must carry a root-level `.portfolio/task.json` record for the current task. It must contain:
- `schema_version`
- `task_id` (same identifier in all 13 repositories)
- `repository` (exact `owner/name`)
- `contribution` (specific, role-fit explanation)
- `deliverables` (one or more real repository-relative paths)
- `evidence` (exact command/result, CI check, test record, review artifact or other verifiable proof)
- `status` (`implemented` or `verified` for completed work)

Reaper also owns the portfolio-level `portfolio-work-order.json`. It must contain exactly one row for every repository in the canonical registry. Each row records the role, the specific contribution, deliverable paths and verification evidence.

The local GitHub Action validates each repository's local task record and its deliverable paths. Reaper's portfolio gate validates the full 13-repository matrix. A task cannot be reported complete while either gate fails.

## 4. No omission, no fake applicability

Forbidden completion states include `N/A`, `not applicable`, `неприменимо`, `skip`, `skipped`, `no change`, `reviewed only`, empty deliverables and unverifiable claims.

When a requested product change conflicts with a repository's safety boundary, license, architecture or capability limits, do not force an unsafe or fictitious product change. Instead, produce a concrete safe contribution in that repository: a compatibility contract, denial test, boundary fixture, migration note, impact analysis with reproducible evidence, adapter specification, or recovery/enablement work. Record an actual blocker only when no safe artifact can be created; the task then remains incomplete and must not be called done.

This rule never authorizes fabricated test results, unsupported claims, unsafe behavior, duplicated ownership, or changes that violate a repository's explicit contracts.

## 5. Repository participation map

| Repository | Mandatory participation lens |
|---|---|
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Native C11 diagnostics, hardware constraints, bounded measurements, ABI/fixture tests and system evidence. |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Canonical task orchestration, language/toolchain participation, portfolio contracts, code generation or cross-repository verification. |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Device/driver trust boundaries, inventory evidence, compatibility contracts and safe lifecycle tests. |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Audio-owned implementation, sample/DSP/render pipeline, deterministic media fixtures and workstation integration. |
| [DAK](https://github.com/Ivan-VHS/DAK) | Duck OS contracts, kernel/platform boundary, desktop integration, native service or system-level verification. |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Exact mathematical definitions, invariant/property tests, reproducible calculations and evidence quality. |
| [SAM](https://github.com/Ivan-VHS/SAM) | PR/task orchestration, policy evaluation, delivery receipts, merge safety and auditability. |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | Methodology, curriculum, terminology, structured learning material, safeguards and handbook verification. |
| [Potreby](https://github.com/Ivan-VHS/Potreby) | Gameplay/content integration, native C++ systems, acceptance scenarios and deterministic regression coverage. |
| [DIND](https://github.com/Ivan-VHS/DIND) | Creative work plans, scene/shot/job contracts, dependency graphs, media hand-off and execution-boundary checks. |
| [Noi](https://github.com/Ivan-VHS/Noi) | Media review, playback/look-development integration, asset/profile contracts and reproducible visual checks. |
| [Builder-UPT](https://github.com/Ivan-VHS/Builder-UPT) | Toolchain discovery, build-plan integration, guarded execution, artifact hashes and delivery receipts. |
| [HopeYouRise](https://github.com/Ivan-VHS/HopeYouRise) | Reusable bounded C17 game-engine runtime (HYR), deterministic simulation and staged rendering foundations. |

## 6. Standard execution sequence

For every task, follow this sequence:

1. **Inventory:** read the current registry and inspect all 13 repository states, instructions, source-of-truth maps, build/test entry points and open work.
2. **Decompose:** write the desired outcome, primary owner, interfaces, risks and 13 distinct repository contributions.
3. **Implement:** make concrete changes in every repository. Reuse the actual host stack and respect each repository's boundaries.
4. **Connect:** add/update the necessary producer-consumer contracts, adapters, fixtures, schemas and documentation.
5. **Verify locally:** run the narrowest relevant checks plus each repository's appropriate suite; record exact commands and results.
6. **Verify globally:** run the Reaper portfolio gate and validate cross-repository compatibility, references and evidence.
7. **Reconcile:** repair omissions, failed checks, stale docs and integration gaps. Do not silently waive a row.
8. **Report:** list all 13 repositories with the exact contribution, artifact paths, check results and PR/commit references. Separate implemented, verified and blocked states honestly.

## 7. Change control

- The 13-repository inventory is the live GitHub-connected set. Reconcile it against GitHub before starting a task; if repositories are added, rename or become inaccessible, update the registry before execution.
- Reaper is the canonical owner of the portfolio work order and global gate. SAM may provide guarded GitHub delivery/merge operations; GitHub branch protection remains authoritative.
- Keep a repository's local architecture, API/ABI, safety, license and test contracts authoritative for its own code.
- Audio production remains exclusively owned by VentuSample.
- The operating-system product and repository are named **DAK**; use that exact name in product, source and user-facing references. The programming language is named **Reaper**.
- Never claim a repository change or a check that was not actually performed.

**Acceptance condition:** all 13 repositories contain their task record, a substantive local deliverable, and verifiable evidence; the central work order contains all 13 rows; both local and portfolio gates pass.


## 8. Unified Reaper repository kernel

Reaper is the single language-level entry point and native dispatch coordinator for the 13-repository portfolio. Use the versioned C17 boundary `ReaperRepositoryProviderV1` and the native dispatch entry point `reaper_repository_call_v1`. The per-repository `integrations/reaper/provider.v1.json` and Reaper source contract describe owner operations; they do not register or execute a native provider by themselves.

A peer counts as runtime-integrated only after its owner-side native callback is linked, explicitly registered, granted only the required effects, bounded by request/response limits, and verified by repository-specific conformance and runtime smoke tests. Until then the correct runtime result is `provider-unavailable`. Reaper must not copy domain engines, bypass owner approval, auto-execute imported source, or report full federation from registry metadata alone.

Canonical kernel: `core/repository_kernel.v1.json` and `core/repository_kernel.rpr`. Reaper core documentation: `docs/REAPER_ECOSYSTEM_CORE.md`.
