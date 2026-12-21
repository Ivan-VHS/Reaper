#include "reaper/toolforge_plan.h"

#include <string.h>

static const ReaperToolforgePlanNode *find_node(
    const ReaperToolforgePlan *plan,
    uint32_t id,
    size_t *index_out
) {
    size_t index;

    for (index = 0U; index < plan->node_count; ++index) {
        if (plan->nodes[index].id == id) {
            if (index_out != NULL) {
                *index_out = index;
            }
            return &plan->nodes[index];
        }
    }
    return NULL;
}

static int compensation_registered(
    const ReaperToolforgePlan *plan,
    uint32_t compensation_id
) {
    size_t index;

    for (index = 0U; index < plan->compensation_count; ++index) {
        if (plan->compensation_ids[index] == compensation_id) {
            return 1;
        }
    }
    return 0;
}

static int fail(
    ReaperToolforgePlanError *error,
    ReaperToolforgePlanStatus status,
    uint32_t node_id,
    uint32_t related_id
) {
    if (error != NULL) {
        error->status = status;
        error->node_id = node_id;
        error->related_id = related_id;
    }
    return (int)status;
}

static ReaperToolforgePlanStatus validate_node(
    const ReaperToolforgePlan *plan,
    const ReaperToolforgePlanNode *node,
    ReaperToolforgePlanReport *report,
    ReaperToolforgePlanError *error
) {
    const uint8_t flags = node->flags;
    const int read_only = (flags & REAPER_TOOLFORGE_NODE_READ_ONLY) != 0U;
    const int mutating = (flags & REAPER_TOOLFORGE_NODE_MUTATING) != 0U;
    const int destructive = (flags & REAPER_TOOLFORGE_NODE_DESTRUCTIVE) != 0U;
    const int approval =
        (flags & REAPER_TOOLFORGE_NODE_APPROVAL_REQUIRED) != 0U;
    const int host_bound = (flags & REAPER_TOOLFORGE_NODE_HOST_BOUND) != 0U;
    size_t dependency_index;

    if (node->id == 0U ||
        node->budget_ms == 0U || node->budget_ms > 60000U ||
        node->reserved != 0U ||
        node->dependency_count > REAPER_TOOLFORGE_MAX_DEPENDENCIES ||
        (flags & (uint8_t)~REAPER_TOOLFORGE_NODE_KNOWN_FLAGS) != 0U) {
        return (ReaperToolforgePlanStatus)fail(
            error, REAPER_TOOLFORGE_PLAN_INVALID_NODE, node->id, 0U);
    }

    if ((read_only && mutating) ||
        (destructive && (!mutating || !approval)) ||
        (mutating && node->effects == 0U) ||
        ((node->effects & REAPER_TOOLFORGE_MUTATING_EFFECT_MASK) != 0U && !mutating) ||
        (host_bound && node->required_capabilities == 0U)) {
        return (ReaperToolforgePlanStatus)fail(
            error, REAPER_TOOLFORGE_PLAN_INVALID_FLAGS, node->id, 0U);
    }

    if (destructive) {
        if (node->compensation_id == 0U ||
            !compensation_registered(plan, node->compensation_id)) {
            return (ReaperToolforgePlanStatus)fail(
                error, REAPER_TOOLFORGE_PLAN_COMPENSATION_REQUIRED,
                node->id, node->compensation_id);
        }
    } else if (node->compensation_id != 0U) {
        return (ReaperToolforgePlanStatus)fail(
            error, REAPER_TOOLFORGE_PLAN_INVALID_FLAGS,
            node->id, node->compensation_id);
    }

    if ((node->required_capabilities & ~REAPER_TOOLFORGE_CAP_KNOWN_MASK) != 0U ||
        (node->required_capabilities & ~plan->granted_capabilities) != 0U) {
        return (ReaperToolforgePlanStatus)fail(
            error, REAPER_TOOLFORGE_PLAN_CAPABILITY_DENIED, node->id, 0U);
    }

    if ((node->effects & ~REAPER_TOOLFORGE_EFFECT_KNOWN_MASK) != 0U) {
        return (ReaperToolforgePlanStatus)fail(
            error, REAPER_TOOLFORGE_PLAN_UNKNOWN_EFFECT, node->id, 0U);
    }

    if ((node->effects & ~plan->allowed_effects) != 0U) {
        return (ReaperToolforgePlanStatus)fail(
            error, REAPER_TOOLFORGE_PLAN_EFFECT_DENIED, node->id, 0U);
    }

    for (dependency_index = 0U;
         dependency_index < node->dependency_count;
         ++dependency_index) {
        const uint32_t dependency_id = node->dependencies[dependency_index];
        size_t previous_index;

        if (dependency_id == 0U || dependency_id == node->id ||
            find_node(plan, dependency_id, NULL) == NULL) {
            return (ReaperToolforgePlanStatus)fail(
                error, REAPER_TOOLFORGE_PLAN_INVALID_DEPENDENCY,
                node->id, dependency_id);
        }

        for (previous_index = 0U;
             previous_index < dependency_index;
             ++previous_index) {
            if (node->dependencies[previous_index] == dependency_id) {
                return (ReaperToolforgePlanStatus)fail(
                    error, REAPER_TOOLFORGE_PLAN_DUPLICATE_DEPENDENCY,
                    node->id, dependency_id);
            }
        }
    }

    if (UINT64_MAX - report->total_budget_ms < node->budget_ms) {
        return (ReaperToolforgePlanStatus)fail(
            error, REAPER_TOOLFORGE_PLAN_BUDGET_EXCEEDED, node->id, 0U);
    }
    report->total_budget_ms += node->budget_ms;
    if (node->memory_bytes > report->peak_memory_bytes) {
        report->peak_memory_bytes = node->memory_bytes;
    }

    report->required_capabilities |= node->required_capabilities;
    report->effects |= node->effects;
    if (mutating) {
        report->mutating_nodes += 1U;
    }
    if (approval) {
        report->approval_required_nodes += 1U;
    }
    if (destructive) {
        report->destructive_nodes += 1U;
    }

    return REAPER_TOOLFORGE_PLAN_OK;
}

ReaperToolforgePlanStatus reaper_toolforge_plan_validate(
    const ReaperToolforgePlan *plan,
    ReaperToolforgePlanReport *report,
    ReaperToolforgePlanError *error
) {
    uint8_t scheduled[REAPER_TOOLFORGE_MAX_NODES] = {0U};
    size_t index;
    size_t step;

    if (report == NULL || plan == NULL) {
        (void)fail(error, REAPER_TOOLFORGE_PLAN_INVALID_ARGUMENT, 0U, 0U);
        return REAPER_TOOLFORGE_PLAN_INVALID_ARGUMENT;
    }
    (void)memset(report, 0, sizeof *report);
    if (error != NULL) {
        error->status = REAPER_TOOLFORGE_PLAN_OK;
        error->node_id = 0U;
        error->related_id = 0U;
    }

    if (plan->nodes == NULL || plan->node_count == 0U) {
        (void)fail(error, REAPER_TOOLFORGE_PLAN_INVALID_ARGUMENT, 0U, 0U);
        return REAPER_TOOLFORGE_PLAN_INVALID_ARGUMENT;
    }
    if (plan->node_count > REAPER_TOOLFORGE_MAX_NODES ||
        plan->compensation_count > REAPER_TOOLFORGE_MAX_COMPENSATIONS ||
        (plan->compensation_count > 0U && plan->compensation_ids == NULL)) {
        (void)fail(error, REAPER_TOOLFORGE_PLAN_NODE_LIMIT, 0U, 0U);
        return REAPER_TOOLFORGE_PLAN_NODE_LIMIT;
    }

    if ((plan->granted_capabilities & ~REAPER_TOOLFORGE_CAP_KNOWN_MASK) != 0U) {
        (void)fail(error, REAPER_TOOLFORGE_PLAN_UNKNOWN_CAPABILITY, 0U, 0U);
        return REAPER_TOOLFORGE_PLAN_UNKNOWN_CAPABILITY;
    }
    if ((plan->allowed_effects & ~REAPER_TOOLFORGE_EFFECT_KNOWN_MASK) != 0U) {
        (void)fail(error, REAPER_TOOLFORGE_PLAN_UNKNOWN_EFFECT, 0U, 0U);
        return REAPER_TOOLFORGE_PLAN_UNKNOWN_EFFECT;
    }
    for (index = 0U; index < plan->compensation_count; ++index) {
        size_t previous_index;
        if (plan->compensation_ids[index] == 0U) {
            (void)fail(error, REAPER_TOOLFORGE_PLAN_COMPENSATION_REQUIRED, 0U, 0U);
            return REAPER_TOOLFORGE_PLAN_COMPENSATION_REQUIRED;
        }
        for (previous_index = 0U; previous_index < index; ++previous_index) {
            if (plan->compensation_ids[previous_index] == plan->compensation_ids[index]) {
                (void)fail(error, REAPER_TOOLFORGE_PLAN_COMPENSATION_REQUIRED, 0U,
                           plan->compensation_ids[index]);
                return REAPER_TOOLFORGE_PLAN_COMPENSATION_REQUIRED;
            }
        }
    }
    for (index = 0U; index < plan->node_count; ++index) {
        size_t previous_index;
        ReaperToolforgePlanStatus status;

        for (previous_index = 0U; previous_index < index; ++previous_index) {
            if (plan->nodes[previous_index].id == plan->nodes[index].id) {
                (void)fail(error, REAPER_TOOLFORGE_PLAN_DUPLICATE_NODE,
                           plan->nodes[index].id, plan->nodes[previous_index].id);
                return REAPER_TOOLFORGE_PLAN_DUPLICATE_NODE;
            }
        }

        status = validate_node(plan, &plan->nodes[index], report, error);
        if (status != REAPER_TOOLFORGE_PLAN_OK) {
            (void)memset(report, 0, sizeof *report);
            return status;
        }
    }

    if (plan->budget_limit_ms == 0U ||
        plan->budget_limit_ms > REAPER_TOOLFORGE_MAX_BUDGET_MS ||
        report->total_budget_ms > plan->budget_limit_ms) {
        (void)fail(error, REAPER_TOOLFORGE_PLAN_BUDGET_EXCEEDED, 0U, 0U);
        (void)memset(report, 0, sizeof *report);
        return REAPER_TOOLFORGE_PLAN_BUDGET_EXCEEDED;
    }
    if (plan->memory_limit_bytes == 0U ||
        plan->memory_limit_bytes > REAPER_TOOLFORGE_MAX_MEMORY_BYTES ||
        report->peak_memory_bytes > plan->memory_limit_bytes) {
        (void)fail(error, REAPER_TOOLFORGE_PLAN_MEMORY_EXCEEDED, 0U, 0U);
        (void)memset(report, 0, sizeof *report);
        return REAPER_TOOLFORGE_PLAN_MEMORY_EXCEEDED;
    }

    /*
     * Stable Kahn sort. A plan is a serial execution contract today; readiness
     * layers and safe parallel execution remain separate capabilities.
     */
    for (step = 0U; step < plan->node_count; ++step) {
        size_t selected = plan->node_count;
        uint32_t selected_id = UINT32_MAX;

        for (index = 0U; index < plan->node_count; ++index) {
            const ReaperToolforgePlanNode *candidate = &plan->nodes[index];
            size_t dependency_index;
            int ready = 1;

            if (scheduled[index] != 0U) {
                continue;
            }

            for (dependency_index = 0U;
                 dependency_index < candidate->dependency_count;
                 ++dependency_index) {
                size_t dependency_position = plan->node_count;
                const uint32_t dependency_id =
                    candidate->dependencies[dependency_index];

                if (find_node(plan, dependency_id, &dependency_position) == NULL ||
                    scheduled[dependency_position] == 0U) {
                    ready = 0;
                    break;
                }
            }

            if (ready != 0 && candidate->id < selected_id) {
                selected = index;
                selected_id = candidate->id;
            }
        }

        if (selected == plan->node_count) {
            (void)fail(error, REAPER_TOOLFORGE_PLAN_CYCLE, 0U, 0U);
            (void)memset(report, 0, sizeof *report);
            return REAPER_TOOLFORGE_PLAN_CYCLE;
        }

        scheduled[selected] = 1U;
        report->order[step] = plan->nodes[selected].id;
        report->order_count += 1U;
    }

    return REAPER_TOOLFORGE_PLAN_OK;
}

const char *reaper_toolforge_plan_status_name(ReaperToolforgePlanStatus status) {
    switch (status) {
        case REAPER_TOOLFORGE_PLAN_OK: return "ok";
        case REAPER_TOOLFORGE_PLAN_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_TOOLFORGE_PLAN_NODE_LIMIT: return "node-limit";
        case REAPER_TOOLFORGE_PLAN_INVALID_NODE: return "invalid-node";
        case REAPER_TOOLFORGE_PLAN_DUPLICATE_NODE: return "duplicate-node";
        case REAPER_TOOLFORGE_PLAN_INVALID_DEPENDENCY: return "invalid-dependency";
        case REAPER_TOOLFORGE_PLAN_DUPLICATE_DEPENDENCY: return "duplicate-dependency";
        case REAPER_TOOLFORGE_PLAN_CYCLE: return "cycle";
        case REAPER_TOOLFORGE_PLAN_CAPABILITY_DENIED: return "capability-denied";
        case REAPER_TOOLFORGE_PLAN_EFFECT_DENIED: return "effect-denied";
        case REAPER_TOOLFORGE_PLAN_BUDGET_EXCEEDED: return "budget-exceeded";
        case REAPER_TOOLFORGE_PLAN_MEMORY_EXCEEDED: return "memory-exceeded";
        case REAPER_TOOLFORGE_PLAN_INVALID_FLAGS: return "invalid-flags";
        case REAPER_TOOLFORGE_PLAN_COMPENSATION_REQUIRED: return "compensation-required";
        case REAPER_TOOLFORGE_PLAN_UNKNOWN_EFFECT: return "unknown-effect";
        case REAPER_TOOLFORGE_PLAN_UNKNOWN_CAPABILITY: return "unknown-capability";
    }
    return "unknown-status";
}
