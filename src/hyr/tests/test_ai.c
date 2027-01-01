#include "hyr/hyr_ai.h"

#include <assert.h>
#include <stdio.h>

static HyrBehaviorResult leaf(void *user_data, const HyrAiContext *context, uint32_t id) {
    uint32_t *calls = (uint32_t *)user_data;
    (void)context;
    ++*calls;
    return id == 2u ? HYR_BT_SUCCESS : HYR_BT_FAILURE;
}

static void test_behavior_tree(void) {
    const HyrBehaviorNode tree[] = {
        {HYR_BT_SEQUENCE, 1u, 2u, 0u},
        {HYR_BT_CONDITION, HYR_AI_NONE, HYR_AI_NONE, 1u},
        {HYR_BT_ACTION, HYR_AI_NONE, HYR_AI_NONE, 2u}
    };
    HyrAiContext context = {7u, {1u, 0u, 1u}, 0u};
    HyrBehaviorResult result = HYR_BT_FAILURE;
    uint32_t visits = 0u;
    uint32_t calls = 0u;
    assert(hyr_bt_tick(tree, 3u, 0u, &context, leaf, &calls, 8u, &result, &visits) == HYR_AI_OK);
    assert(result == HYR_BT_FAILURE && visits == 2u && calls == 1u);
}

static void test_behavior_cycle_rejected(void) {
    const HyrBehaviorNode tree[] = {{HYR_BT_INVERTER, 0u, HYR_AI_NONE, 0u}};
    assert(hyr_bt_validate(tree, 1u, 0u) == HYR_AI_INVALID);
}

static void test_goap(void) {
    const HyrGoapAction actions[] = {
        {10u, 0u, 0u, 1u, 0u, 2u, 0u},
        {20u, 1u, 0u, 2u, 0u, 3u, 0u},
        {30u, 0u, 0u, 2u, 0u, 8u, 0u}
    };
    HyrGoapScratch scratch;
    uint32_t plan[4] = {0u};
    size_t count = 0u;
    assert(hyr_goap_plan(0u, (HyrGoapGoal){3u, 0u}, actions, 3u, 100u,
        &scratch, plan, 4u, &count) == HYR_AI_OK);
    assert(count == 2u && plan[0] == 10u && plan[1] == 20u);
    assert(hyr_goap_plan(0u, (HyrGoapGoal){3u, 0u}, actions, 3u, 1u,
        &scratch, plan, 4u, &count) == HYR_AI_BUDGET_EXCEEDED);
}

static void test_utility(void) {
    const HyrUtilityOption options[] = {
        {7u, 100, 1u}, {5u, 100, 1u}, {1u, 900, 0u}
    };
    uint32_t id = 0u;
    int32_t score = 0;
    assert(hyr_utility_choose(options, 3u, &id, &score) == HYR_AI_OK);
    assert(id == 5u && score == 100);
    {
        HyrUtilityOption oversized[HYR_AI_MAX_UTILITY_OPTIONS + 1u];
        assert(hyr_utility_choose(oversized, HYR_AI_MAX_UTILITY_OPTIONS + 1u,
            &id, &score) == HYR_AI_CAPACITY);
    }
}

static void test_scheduler(void) {
    const HyrAiAgentSlot agents[] = {
        {1u, 1u, 0u, 1u}, {2u, 1u, 9u, 1u}, {3u, 2u, 0u, 1u}
    };
    size_t indices[2];
    size_t count = 0u;
    size_t next = 0u;
    assert(hyr_ai_schedule(agents, 3u, 9u, 2u, 1u, indices, 2u, &count, &next) == HYR_AI_OK);
    assert(count == 1u && indices[0] == 2u && next == 0u);
}

static void test_external_proposal_gate(void) {
    const uint32_t legal[] = {1u, 2u, 3u};
    HyrAiProposal proposal = {1u, 3u, 12u, {99u, 4u, 2u}};
    HyrAiDecision decision;
    assert(hyr_ai_admit_proposal(&proposal, 12u, proposal.actor, legal, 3u, 1u, &decision) == HYR_AI_OK);
    assert(decision.action_id == 3u && decision.used_fallback == 0u);
    proposal.target_tick = 11u;
    assert(hyr_ai_admit_proposal(&proposal, 12u, proposal.actor, legal, 3u, 1u, &decision) == HYR_AI_OK);
    assert(decision.action_id == 1u && decision.used_fallback == 1u);
    assert(decision.proposal_status == HYR_AI_STALE);
}

static void test_navigation(void) {
    const uint8_t walkable[] = {
        1,1,1,1,
        0,0,1,0,
        1,1,1,1
    };
    HyrNavScratch scratch;
    uint16_t path[12];
    size_t count = 0u;
    assert(hyr_nav_find_path((HyrNavGrid){walkable, 12u, 4u, 3u}, 0u, 11u,
        12u, &scratch, path, 12u, &count) == HYR_AI_OK);
    assert(path[0] == 0u && path[count - 1u] == 11u && count == 6u);
    assert(hyr_nav_find_path((HyrNavGrid){walkable, 12u, 4u, 3u}, 0u, 11u,
        1u, &scratch, path, 12u, &count) == HYR_AI_BUDGET_EXCEEDED);
}

int main(void) {
    test_behavior_tree();
    test_behavior_cycle_rejected();
    test_goap();
    test_utility();
    test_scheduler();
    test_external_proposal_gate();
    test_navigation();
    puts("HYR AI tests passed");
    return 0;
}
