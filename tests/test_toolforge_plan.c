#include "reaper/toolforge_plan.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static ReaperToolforgePlanNode make_node(
    uint32_t id,
    uint32_t budget,
    uint64_t memory,
    uint64_t capabilities,
    uint64_t effects,
    uint8_t flags
) {
    ReaperToolforgePlanNode node = {0};
    node.id = id;
    node.budget_ms = budget;
    node.memory_bytes = memory;
    node.required_capabilities = capabilities;
    node.effects = effects;
    node.flags = flags;
    return node;
}

static ReaperToolforgePlan base_plan(
    const ReaperToolforgePlanNode *nodes,
    size_t count
) {
    ReaperToolforgePlan plan = {0};
    plan.nodes = nodes;
    plan.node_count = count;
    plan.granted_capabilities = REAPER_TOOLFORGE_CAP_KNOWN_MASK;
    plan.allowed_effects = REAPER_TOOLFORGE_EFFECT_KNOWN_MASK;
    plan.budget_limit_ms = 1000U;
    plan.memory_limit_bytes = UINT64_C(1024) * UINT64_C(1024);
    return plan;
}

int main(void) {
    ReaperToolforgePlanNode nodes[4];
    ReaperToolforgePlan plan;
    ReaperToolforgePlanReport report;
    ReaperToolforgePlanError error = {0};

    nodes[0] = make_node(
        40U, 13U, 10U, UINT64_C(1) << 3,
        REAPER_TOOLFORGE_EFFECT_FILE_WRITE,
        REAPER_TOOLFORGE_NODE_MUTATING |
        REAPER_TOOLFORGE_NODE_APPROVAL_REQUIRED |
        REAPER_TOOLFORGE_NODE_HOST_BOUND
    );
    nodes[1] = make_node(
        30U, 11U, 50U, UINT64_C(1) << 9, 0U,
        REAPER_TOOLFORGE_NODE_READ_ONLY | REAPER_TOOLFORGE_NODE_HOST_BOUND
    );
    nodes[1].dependencies[0] = 10U;
    nodes[1].dependencies[1] = 20U;
    nodes[1].dependency_count = 2U;
    nodes[2] = make_node(
        20U, 7U, 200U, UINT64_C(1) << 0,
        REAPER_TOOLFORGE_EFFECT_PROCESS,
        REAPER_TOOLFORGE_NODE_READ_ONLY | REAPER_TOOLFORGE_NODE_HOST_BOUND
    );
    nodes[3] = make_node(
        10U, 5U, 100U, UINT64_C(1) << 5,
        REAPER_TOOLFORGE_EFFECT_FILE_READ,
        REAPER_TOOLFORGE_NODE_READ_ONLY | REAPER_TOOLFORGE_NODE_HOST_BOUND
    );
    plan = base_plan(nodes, 4U);
    plan.budget_limit_ms = 100U;
    plan.memory_limit_bytes = 256U;

    assert(reaper_toolforge_plan_validate(&plan, &report, &error) ==
           REAPER_TOOLFORGE_PLAN_OK);
    assert(report.order_count == 4U);
    assert(report.order[0] == 10U);
    assert(report.order[1] == 20U);
    assert(report.order[2] == 30U);
    assert(report.order[3] == 40U);
    assert(report.total_budget_ms == 36U);
    assert(report.peak_memory_bytes == 200U);
    assert(report.mutating_nodes == 1U);
    assert(report.approval_required_nodes == 1U);
    assert(report.destructive_nodes == 0U);

    nodes[1].dependencies[1] = 10U;
    assert(reaper_toolforge_plan_validate(&plan, &report, &error) ==
           REAPER_TOOLFORGE_PLAN_DUPLICATE_DEPENDENCY);
    assert(error.node_id == 30U && error.related_id == 10U);
    nodes[1].dependencies[1] = 20U;

    nodes[1].dependencies[0] = 99U;
    assert(reaper_toolforge_plan_validate(&plan, &report, &error) ==
           REAPER_TOOLFORGE_PLAN_INVALID_DEPENDENCY);
    nodes[1].dependencies[0] = 10U;

    nodes[0].required_capabilities = UINT64_C(1) << 40;
    assert(reaper_toolforge_plan_validate(&plan, &report, &error) ==
           REAPER_TOOLFORGE_PLAN_CAPABILITY_DENIED);
    nodes[0].required_capabilities = UINT64_C(1) << 3;

    plan.granted_capabilities = UINT64_MAX;
    assert(reaper_toolforge_plan_validate(&plan, &report, &error) ==
           REAPER_TOOLFORGE_PLAN_UNKNOWN_CAPABILITY);
    plan.granted_capabilities = REAPER_TOOLFORGE_CAP_KNOWN_MASK;

    nodes[0].effects = UINT64_C(1) << 40;
    assert(reaper_toolforge_plan_validate(&plan, &report, &error) ==
           REAPER_TOOLFORGE_PLAN_UNKNOWN_EFFECT);
    nodes[0].effects = REAPER_TOOLFORGE_EFFECT_FILE_WRITE;

    nodes[0].flags = REAPER_TOOLFORGE_NODE_READ_ONLY | REAPER_TOOLFORGE_NODE_HOST_BOUND;
    assert(reaper_toolforge_plan_validate(&plan, &report, &error) ==
           REAPER_TOOLFORGE_PLAN_INVALID_FLAGS);
    nodes[0].flags = REAPER_TOOLFORGE_NODE_MUTATING |
                     REAPER_TOOLFORGE_NODE_APPROVAL_REQUIRED |
                     REAPER_TOOLFORGE_NODE_HOST_BOUND;

    nodes[0].effects = REAPER_TOOLFORGE_EFFECT_DEVICE_WRITE;
    plan.allowed_effects = REAPER_TOOLFORGE_EFFECT_FILE_READ |
                           REAPER_TOOLFORGE_EFFECT_FILE_WRITE |
                           REAPER_TOOLFORGE_EFFECT_PROCESS;
    assert(reaper_toolforge_plan_validate(&plan, &report, &error) ==
           REAPER_TOOLFORGE_PLAN_EFFECT_DENIED);
    nodes[0].effects = REAPER_TOOLFORGE_EFFECT_FILE_WRITE;
    plan.allowed_effects = REAPER_TOOLFORGE_EFFECT_KNOWN_MASK;

    plan.budget_limit_ms = 35U;
    assert(reaper_toolforge_plan_validate(&plan, &report, &error) ==
           REAPER_TOOLFORGE_PLAN_BUDGET_EXCEEDED);
    plan.budget_limit_ms = 100U;

    plan.memory_limit_bytes = 199U;
    assert(reaper_toolforge_plan_validate(&plan, &report, &error) ==
           REAPER_TOOLFORGE_PLAN_MEMORY_EXCEEDED);
    plan.memory_limit_bytes = REAPER_TOOLFORGE_MAX_MEMORY_BYTES + 1U;
    assert(reaper_toolforge_plan_validate(&plan, &report, &error) ==
           REAPER_TOOLFORGE_PLAN_MEMORY_EXCEEDED);
    plan.memory_limit_bytes = 256U;

    plan.budget_limit_ms = REAPER_TOOLFORGE_MAX_BUDGET_MS + 1U;
    assert(reaper_toolforge_plan_validate(&plan, &report, &error) ==
           REAPER_TOOLFORGE_PLAN_BUDGET_EXCEEDED);
    plan.budget_limit_ms = 100U;

    nodes[0].budget_ms = 0U;
    assert(reaper_toolforge_plan_validate(&plan, &report, &error) ==
           REAPER_TOOLFORGE_PLAN_INVALID_NODE);
    nodes[0].budget_ms = 13U;

    {
        ReaperToolforgePlanNode duplicate_nodes[2];
        ReaperToolforgePlan duplicate_plan;

        duplicate_nodes[0] = make_node(
            77U, 1U, 0U, 0U, 0U, REAPER_TOOLFORGE_NODE_READ_ONLY);
        duplicate_nodes[1] = make_node(
            77U, 1U, 0U, 0U, 0U, REAPER_TOOLFORGE_NODE_READ_ONLY);
        duplicate_plan = base_plan(duplicate_nodes, 2U);
        assert(reaper_toolforge_plan_validate(
            &duplicate_plan, &report, &error) ==
            REAPER_TOOLFORGE_PLAN_DUPLICATE_NODE);
        assert(error.node_id == 77U && error.related_id == 77U);
    }

    nodes[1].dependencies[0] = 40U;
    nodes[0].dependencies[0] = 30U;
    nodes[0].dependency_count = 1U;
    assert(reaper_toolforge_plan_validate(&plan, &report, &error) ==
           REAPER_TOOLFORGE_PLAN_CYCLE);
    nodes[1].dependencies[0] = 10U;
    nodes[0].dependency_count = 0U;

    {
        ReaperToolforgePlanNode destructive = make_node(
            77U, 1U, 1U, UINT64_C(1) << 3,
            REAPER_TOOLFORGE_EFFECT_FILE_WRITE,
            REAPER_TOOLFORGE_NODE_MUTATING |
            REAPER_TOOLFORGE_NODE_DESTRUCTIVE |
            REAPER_TOOLFORGE_NODE_APPROVAL_REQUIRED |
            REAPER_TOOLFORGE_NODE_HOST_BOUND
        );
        ReaperToolforgePlan compensation_plan = base_plan(&destructive, 1U);
        uint32_t compensation_ids[] = {9001U};

        compensation_plan.compensation_ids = compensation_ids;
        compensation_plan.compensation_count = 1U;
        assert(reaper_toolforge_plan_validate(
            &compensation_plan, &report, &error) ==
            REAPER_TOOLFORGE_PLAN_COMPENSATION_REQUIRED);

        destructive.compensation_id = 9001U;
        assert(reaper_toolforge_plan_validate(
            &compensation_plan, &report, &error) == REAPER_TOOLFORGE_PLAN_OK);
    }

    assert(strcmp(reaper_toolforge_plan_status_name(
        REAPER_TOOLFORGE_PLAN_CYCLE), "cycle") == 0);
    assert(strcmp(reaper_toolforge_plan_status_name(
        REAPER_TOOLFORGE_PLAN_UNKNOWN_CAPABILITY), "unknown-capability") == 0);
    puts("Reaper Toolforge plan tests passed.");
    return 0;
}
