# Workframe creation and autoscaling v1

Schema: reaper.workframe.autoscaling.v1  
Status: executable Reaper reference module; native compiler parity is not implied.

## Language surface

Import frameworks/workframe_autoscaling.rpr and use its exported pure functions:

- workframe_catalog() / workframe_find(name) resolve the 60 versioned entries.
- workframe_autocreate_many(specs, budget) expands each `[template_id, kind, minimum, maximum]` declaration into a deterministic initial replica plan.
- workframe_next_instances(current, observed_bps, target_bps, minimum, maximum, max_step) computes one bounded scaling decision.
- workframe_autoscale_many(specs, loads_bps, budget, max_step) reconciles a complete multi-template graph. Each spec is `[template_id, kind, current, minimum, maximum, target_bps]`.

Load values use basis points from 0 to 10,000. Scale out begins at 120% of target; scale in begins at 60% of target. Values in the middle band preserve the current count. Every evaluation changes a template by at most max_step.

## Example

    import "../frameworks/workframe_autoscaling.rpr" as workframe

    make initial := workframe["workframe_autocreate_many"]([
        ["cpu.workers", "ворк", 2, 8],
        ["mesh.workers", "воркфрейм-сетка", 1, 4]
    ], 12)

    make current := [
        ["cpu.workers", "ворк", 2, 1, 8, 7000],
        ["mesh.workers", "воркфрейм-сетка", 1, 1, 4, 6500]
    ]

    make next := workframe["workframe_autoscale_many"](current, [9000, 8200], 12, 1)
    emit size(initial)
    emit size(next)

## Guarantees and boundaries

- Plans are deterministic, ordered by declaration and replica index, and bounded to 1,024 instances per call.
- Duplicate template IDs, unknown kinds, malformed bounds, oversized budgets and incomplete observations are rejected before a plan is returned.
- The scale controller is stateless and uses fixed thresholds. A caller owns sampling cadence, persistence, cooldown state and applying the plan.
- The module only creates a software plan. It does not start threads or processes, allocate device resources, open files, access the network or touch hardware.
- The existing reference interpreter executes this .rpr module. Native C17 compiler parity is not claimed by this module alone.

The catalogue keeps stable ASCII IDs and the supplied Russian labels. The repeated фреймпакет spelling has a second explicit ID (workframe.frame-package-reuse.v1) so both supplied entries remain addressable without colliding IDs.
