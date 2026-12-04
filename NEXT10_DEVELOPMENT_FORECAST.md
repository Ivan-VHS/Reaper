# NEXT-10 Development Forecast

**Status:** Repository-wide engineering procedure  
**Purpose:** At every implementation task, maintain a rolling, evidence-based forecast of the next ten meaningful development stages.

## Operating principle

Forecast the next ten *project-specific* stages from the actual task, repository state, architecture, dependencies, risk, available evidence and acceptance criteria. This is a planning horizon, not a promise that the work contains exactly ten stages or that stages must be executed linearly. Mark uncertainty explicitly; never invent certainty or report forecast work as completed.

## Required forecast record

Before implementation, create or update a task-local forecast in the issue, plan, or work log. If the task is substantial, use `docs/engineering/next10/<task-slug>.md` (create the directory when appropriate). Keep it concise and update it after every meaningful milestone, failed check, scope change or newly discovered dependency.

For each of the ten forecast slots record:

1. **Stage / outcome** — a concrete deliverable, not a vague activity.
2. **Reason and dependency** — why it is next and what must precede it.
3. **Evidence / acceptance gate** — observable proof that it is complete.
4. **Risk and contingency** — likely blocker, mitigation or alternate route.
5. **Confidence** — High / Medium / Low, grounded in known repository evidence.
6. **Status** — Predicted / Ready / In progress / Blocked / Verified / Superseded.

Include an explicit **Known / Inferred / Unknown** section. A forecast must distinguish repository facts from assumptions and unresolved questions.

## Forecast algorithm

1. **Read before write:** inspect task context, applicable `AGENTS.md`, repository tree, architecture/contracts, build manifests, dependency graph, CI, relevant source, tests, history and existing plans. For hardware-facing work inspect device/backend boundaries and real-target constraints.
2. **Define the outcome:** clarify user-visible behavior, non-goals, compatibility constraints, APIs/ABI/syscalls/data formats, performance/security requirements and release target.
3. **Build a dependency graph:** split the work into small contract-bound deliverables; identify critical path, parallelizable work and integration points.
4. **Generate ten horizon stages:** start with the immediate verified next step; continue through design, implementation, integration, validation, hardening, documentation and delivery only where applicable. Adapt stages to the actual domain—research, OS, language, IDE, package system, desktop app or scientific project.
5. **Attach gates:** each stage must have a falsifiable completion test, artifact, review or evidence. Prefer executable checks over subjective “done”.
6. **Rank uncertainty:** estimate confidence from code/test/contract evidence. Put high-impact unknowns early as discovery spikes; do not bury them in distant forecast slots.
7. **Execute the first ready stage:** do not attempt all ten blindly. Re-plan when a dependency, test result, design decision or scope change invalidates the forecast.
8. **Receding-horizon update:** after each stage, mark evidence and actual result, remove obsolete predictions, promote the next ready stage, and refill the horizon to ten future stages. Preserve a brief change rationale.
9. **Close the loop:** verify the delivered behavior, run relevant tests/builds/security checks, review the diff, update docs and release/rollback notes as appropriate. Report only checks actually run and results actually observed.

## Quality and safety constraints

- Never fabricate repository inspection, test output, benchmark data, hardware availability, or confidence.
- Forecasts do not authorize destructive actions, deployment, releases, hardware writes, credential access, or external side effects; those require the project's existing approvals and safety policies.
- Preserve existing architecture, user requirements, compatibility and domain-specific source-of-truth rules. Do not force a generic phase template onto every task.
- Avoid false precision: estimates may be ranges or qualitative; explicitly identify schedule and technical uncertainty.
- If the task is trivial, still forecast ten appropriately small outcomes (including verification and integration) or state why fewer meaningful stages exist and use remaining slots for downstream validation/maintenance—not artificial scope inflation.
- Do not create production placeholders to satisfy a forecast. Every committed stage must be real, integrated and verified to the extent feasible.
- A blocked stage must name the blocker, evidence needed and next safe action.

## Default stage taxonomy (adapt, do not mechanically copy)

1. Task framing and repository reconnaissance
2. Requirements, invariants and acceptance contracts
3. Architecture / dependency / risk decision
4. Design spike or proof of feasibility
5. Core implementation
6. Boundary handling and integration
7. Unit, negative, edge and regression tests
8. System, performance, security or real-target validation
9. Documentation, migration and operational readiness
10. Final review, reproducible verification and delivery / next forecast

The ten slots are rolling: when a stage is verified, update the horizon rather than leaving a stale static list.

## Completion report

At task completion summarize: **delivered**, **verified (commands/results)**, **not verified and why**, **forecast accuracy / changed assumptions**, and **next ten stages** if work continues.
