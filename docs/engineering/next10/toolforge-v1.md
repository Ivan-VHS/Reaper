# NEXT-10 — Reaper Toolforge

## Outcome

Consolidate the deleted system-tool responsibilities into one Reaper-owned operations workbench. Preserve the 66-source migration provenance map; do not recreate the old per-file/tool implementation layout.

## Known / inferred / unknown

- **Known:** Reaper already has an Engine Foundry, Game Forge, typed registry, System Host ABI and deterministic graph-analysis concepts.
- **Known:** C17 is required as a native implementation anchor; Reaper owns general policy and orchestration.
- **Inferred:** the old script collection can be replaced by a small set of composable Reaper domain modules and one bounded native plan algorithm.
- **Unknown:** no target qualification is available for host image writes, real desktop presentation, package downloads, hardware probing or executable launch.

## Ten-stage horizon

| # | Outcome | Acceptance evidence | Confidence | Status |
|---|---|---|---|---|
| 1 | Reconcile prior prototype and source history | Exact branch/base and 66-entry migration inventory | High | Verified |
| 2 | Establish Toolforge domain model | 12 domain records, ownership and migration map validate | High | In progress |
| 3 | Build WorkGraph | Deterministic DAG order, layers, budgets and impact closure | High | Ready |
| 4 | Build Authority Broker | Least capability, plan-bound trusted approval and expiry checks | High | Ready |
| 5 | Build TxnGuard | State machine, prepare/stage/verify/commit and compensation | High | Ready |
| 6 | Build Capsule Resolver | Version compatibility, dependency order and package admission | High | Ready |
| 7 | Build Compat Radar / Image Composer / Workspace Studio | PE/runtime/image/window geometry and shell-free argv checks | Medium | Ready |
| 8 | Build native C17 graph planner + host operation bridge | Bounded arrays, deterministic ordering, negative and boundary tests | High | Ready |
| 9 | Integrate Reaper and native conformance into CTest/CI | CI passes on supported platforms and branch diff is clean | Medium | Ready |
| 10 | Qualify host adapters independently | Per-platform evidence for storage, processes, graphics, crypto and devices | Low | Blocked pending target adapters |

## Execution boundary

Only plan construction and validation are performed here. The host owns durable or privileged effects. A successful policy check is not a successful OS operation.
