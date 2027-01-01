#include "hyr/hyr_ai.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

#define BT_NO_CHILD UINT32_MAX
#define GOAP_OPEN UINT8_C(1)
#define GOAP_NO_PARENT UINT16_MAX
#define NAV_NO_PARENT UINT16_MAX

static HyrAiStatus bt_validate_node(
    const HyrBehaviorNode *nodes, size_t count, uint32_t index,
    uint64_t path, size_t depth) {
    const HyrBehaviorNode *node;
    uint64_t bit;
    HyrAiStatus status;

    if (index >= count || depth >= count || index >= 64u) return HYR_AI_INVALID;
    bit = UINT64_C(1) << index;
    if ((path & bit) != 0u) return HYR_AI_INVALID;
    path |= bit;
    node = &nodes[index];

    switch (node->kind) {
        case HYR_BT_SEQUENCE:
        case HYR_BT_SELECTOR:
            if (node->left == BT_NO_CHILD || node->right == BT_NO_CHILD) return HYR_AI_INVALID;
            status = bt_validate_node(nodes, count, node->left, path, depth + 1u);
            if (status != HYR_AI_OK) return status;
            return bt_validate_node(nodes, count, node->right, path, depth + 1u);
        case HYR_BT_INVERTER:
            if (node->left == BT_NO_CHILD || node->right != BT_NO_CHILD) return HYR_AI_INVALID;
            return bt_validate_node(nodes, count, node->left, path, depth + 1u);
        case HYR_BT_CONDITION:
        case HYR_BT_ACTION:
            return node->left == BT_NO_CHILD && node->right == BT_NO_CHILD
                ? HYR_AI_OK : HYR_AI_INVALID;
        default:
            return HYR_AI_INVALID;
    }
}

HyrAiStatus hyr_bt_validate(const HyrBehaviorNode *nodes, size_t node_count, uint32_t root) {
    if (nodes == NULL || node_count == 0u || node_count > HYR_AI_MAX_BT_NODES || root >= node_count) {
        return HYR_AI_INVALID;
    }
    return bt_validate_node(nodes, node_count, root, 0u, 0u);
}

static HyrAiStatus bt_evaluate_node(
    const HyrBehaviorNode *nodes, uint32_t index, const HyrAiContext *context,
    HyrBehaviorLeafFn leaf, void *user_data, uint32_t *remaining,
    uint32_t *visits, HyrBehaviorResult *out_result) {
    const HyrBehaviorNode *node = &nodes[index];
    HyrBehaviorResult left_result;
    HyrAiStatus status;

    if (*remaining == 0u) return HYR_AI_BUDGET_EXCEEDED;
    --(*remaining);
    ++(*visits);

    if (node->kind == HYR_BT_CONDITION || node->kind == HYR_BT_ACTION) {
        HyrBehaviorResult result = leaf(user_data, context, node->leaf_id);
        if (result != HYR_BT_FAILURE && result != HYR_BT_SUCCESS && result != HYR_BT_RUNNING) {
            return HYR_AI_REJECTED;
        }
        *out_result = result;
        return HYR_AI_OK;
    }

    status = bt_evaluate_node(nodes, node->left, context, leaf, user_data,
                              remaining, visits, &left_result);
    if (status != HYR_AI_OK) return status;

    if (node->kind == HYR_BT_INVERTER) {
        *out_result = left_result == HYR_BT_SUCCESS ? HYR_BT_FAILURE
            : (left_result == HYR_BT_FAILURE ? HYR_BT_SUCCESS : HYR_BT_RUNNING);
        return HYR_AI_OK;
    }
    if (node->kind == HYR_BT_SEQUENCE) {
        if (left_result != HYR_BT_SUCCESS) {
            *out_result = left_result;
            return HYR_AI_OK;
        }
        return bt_evaluate_node(nodes, node->right, context, leaf, user_data,
                                remaining, visits, out_result);
    }
    if (left_result != HYR_BT_FAILURE) {
        *out_result = left_result;
        return HYR_AI_OK;
    }
    return bt_evaluate_node(nodes, node->right, context, leaf, user_data,
                            remaining, visits, out_result);
}

HyrAiStatus hyr_bt_tick(
    const HyrBehaviorNode *nodes, size_t node_count, uint32_t root,
    const HyrAiContext *context, HyrBehaviorLeafFn leaf, void *user_data,
    uint32_t visit_budget, HyrBehaviorResult *out_result, uint32_t *out_visits) {
    uint32_t remaining;
    uint32_t visits = 0u;
    HyrBehaviorResult result;
    HyrAiStatus status;

    if (context == NULL || leaf == NULL || visit_budget == 0u ||
        out_result == NULL || out_visits == NULL) return HYR_AI_INVALID;
    status = hyr_bt_validate(nodes, node_count, root);
    if (status != HYR_AI_OK) return status;
    remaining = visit_budget;
    status = bt_evaluate_node(nodes, root, context, leaf, user_data,
                              &remaining, &visits, &result);
    if (status != HYR_AI_OK) return status;
    *out_result = result;
    *out_visits = visits;
    return HYR_AI_OK;
}

static int goap_goal_met(uint64_t state, HyrGoapGoal goal) {
    return (state & goal.require_facts) == goal.require_facts &&
        (state & goal.forbid_facts) == 0u;
}

static int goap_action_valid(const HyrGoapAction *action) {
    return action->action_id != 0u && action->cost > 0u && action->reserved == 0u &&
        (action->require_facts & action->forbid_facts) == 0u &&
        (action->add_facts & action->remove_facts) == 0u;
}

HyrAiStatus hyr_goap_plan(
    uint64_t initial_facts, HyrGoapGoal goal, const HyrGoapAction *actions,
    size_t action_count, uint32_t max_expansions, HyrGoapScratch *scratch,
    uint32_t *out_action_ids, size_t output_capacity, size_t *out_action_count) {
    size_t i;
    uint32_t expansions = 0u;
    size_t current;
    size_t goal_index = SIZE_MAX;
    uint32_t reversed[HYR_AI_MAX_GOAP_STATES];
    size_t plan_count = 0u;
    int has_open = 1;

    if (actions == NULL || action_count == 0u || action_count > HYR_AI_MAX_GOAP_ACTIONS ||
        max_expansions == 0u || scratch == NULL || out_action_count == NULL ||
        (output_capacity > 0u && out_action_ids == NULL) ||
        (goal.require_facts & goal.forbid_facts) != 0u) return HYR_AI_INVALID;
    for (i = 0u; i < action_count; ++i) {
        if (!goap_action_valid(&actions[i])) return HYR_AI_INVALID;
        if (i > 0u && actions[i - 1u].action_id >= actions[i].action_id) return HYR_AI_INVALID;
    }

    memset(scratch, 0, sizeof(*scratch));
    scratch->count = 1u;
    scratch->states[0] = initial_facts;
    scratch->parents[0] = GOAP_NO_PARENT;
    scratch->parent_actions[0] = GOAP_NO_PARENT;
    scratch->flags[0] = GOAP_OPEN;

    while (has_open && expansions < max_expansions) {
        uint32_t best_cost = UINT32_MAX;
        uint64_t best_state = UINT64_MAX;
        current = SIZE_MAX;

        for (i = 0u; i < scratch->count; ++i) {
            if ((scratch->flags[i] & GOAP_OPEN) != 0u &&
                (scratch->costs[i] < best_cost ||
                 (scratch->costs[i] == best_cost && scratch->states[i] < best_state))) {
                current = i;
                best_cost = scratch->costs[i];
                best_state = scratch->states[i];
            }
        }
        if (current == SIZE_MAX) {
            has_open = 0;
            break;
        }
        if (goap_goal_met(scratch->states[current], goal)) {
            goal_index = current;
            break;
        }

        scratch->flags[current] = 0u;
        ++expansions;
        for (i = 0u; i < action_count; ++i) {
            uint64_t state = scratch->states[current];
            uint64_t next_state;
            uint32_t next_cost;
            size_t found = SIZE_MAX;
            size_t j;

            if ((state & actions[i].require_facts) != actions[i].require_facts ||
                (state & actions[i].forbid_facts) != 0u) continue;
            next_state = (state & ~actions[i].remove_facts) | actions[i].add_facts;
            if (next_state == state || best_cost > UINT32_MAX - actions[i].cost) continue;
            next_cost = best_cost + actions[i].cost;

            for (j = 0u; j < scratch->count; ++j) {
                if (scratch->states[j] == next_state) {
                    found = j;
                    break;
                }
            }
            if (found != SIZE_MAX) {
                if (next_cost < scratch->costs[found]) {
                    scratch->costs[found] = next_cost;
                    scratch->parents[found] = (uint16_t)current;
                    scratch->parent_actions[found] = (uint16_t)i;
                    scratch->flags[found] = GOAP_OPEN;
                }
                continue;
            }
            if (scratch->count >= (size_t)HYR_AI_MAX_GOAP_STATES) return HYR_AI_CAPACITY;
            found = scratch->count++;
            scratch->states[found] = next_state;
            scratch->costs[found] = next_cost;
            scratch->parents[found] = (uint16_t)current;
            scratch->parent_actions[found] = (uint16_t)i;
            scratch->flags[found] = GOAP_OPEN;
        }
    }

    if (goal_index == SIZE_MAX) return has_open ? HYR_AI_BUDGET_EXCEEDED : HYR_AI_NO_PLAN;
    current = goal_index;
    while (scratch->parents[current] != GOAP_NO_PARENT) {
        uint16_t action_index = scratch->parent_actions[current];
        if (action_index >= action_count || plan_count >= HYR_AI_MAX_GOAP_STATES) return HYR_AI_INVALID;
        reversed[plan_count++] = actions[action_index].action_id;
        current = scratch->parents[current];
        if (current >= scratch->count) return HYR_AI_INVALID;
    }
    *out_action_count = plan_count;
    if (output_capacity < plan_count) return HYR_AI_BUFFER_SMALL;
    for (i = 0u; i < plan_count; ++i) out_action_ids[i] = reversed[plan_count - i - 1u];
    return HYR_AI_OK;
}

HyrAiStatus hyr_utility_choose(
    const HyrUtilityOption *options, size_t option_count,
    uint32_t *out_action_id, int32_t *out_score_q16) {
    size_t i;
    size_t selected = SIZE_MAX;
    if (options == NULL || option_count == 0u || out_action_id == NULL ||
        out_score_q16 == NULL) return HYR_AI_INVALID;
    if (option_count > (size_t)HYR_AI_MAX_UTILITY_OPTIONS) return HYR_AI_CAPACITY;
    for (i = 0u; i < option_count; ++i) {
        size_t j;
        if (options[i].action_id == 0u || options[i].enabled > 1u) return HYR_AI_INVALID;
        for (j = i + 1u; j < option_count; ++j) {
            if (options[i].action_id == options[j].action_id) return HYR_AI_INVALID;
        }
        if (options[i].enabled == 0u) continue;
        if (selected == SIZE_MAX || options[i].score_q16 > options[selected].score_q16 ||
            (options[i].score_q16 == options[selected].score_q16 &&
             options[i].action_id < options[selected].action_id)) selected = i;
    }
    if (selected == SIZE_MAX) return HYR_AI_NO_PLAN;
    *out_action_id = options[selected].action_id;
    *out_score_q16 = options[selected].score_q16;
    return HYR_AI_OK;
}

HyrAiStatus hyr_ai_schedule(
    const HyrAiAgentSlot *agents, size_t agent_count, uint64_t tick,
    size_t cursor, size_t decision_budget, size_t *out_indices,
    size_t output_capacity, size_t *out_count, size_t *out_next_cursor) {
    size_t selected[HYR_AI_MAX_AGENTS];
    size_t count = 0u;
    size_t scan;
    size_t i;

    if (agents == NULL || agent_count == 0u || agent_count > HYR_AI_MAX_AGENTS ||
        cursor >= agent_count || decision_budget == 0u || out_count == NULL ||
        out_next_cursor == NULL || (output_capacity > 0u && out_indices == NULL)) {
        return HYR_AI_INVALID;
    }
    for (i = 0u; i < agent_count; ++i) {
        size_t j;
        if (agents[i].agent_id == 0u || agents[i].generation == 0u || agents[i].enabled > 1u) {
            return HYR_AI_INVALID;
        }
        for (j = i + 1u; j < agent_count; ++j) {
            if (agents[i].agent_id == agents[j].agent_id) return HYR_AI_INVALID;
        }
    }

    for (scan = 0u; scan < agent_count && count < decision_budget; ++scan) {
        size_t index = (cursor + scan) % agent_count;
        if (agents[index].enabled != 0u && agents[index].next_decision_tick <= tick) {
            selected[count++] = index;
        }
    }
    *out_count = count;
    *out_next_cursor = count == 0u ? (cursor + 1u) % agent_count
        : (selected[count - 1u] + 1u) % agent_count;
    if (output_capacity < count) return HYR_AI_BUFFER_SMALL;
    for (i = 0u; i < count; ++i) out_indices[i] = selected[i];
    return HYR_AI_OK;
}

static int legal_action_contains(const uint32_t *legal, size_t count, uint32_t action_id) {
    size_t i;
    for (i = 0u; i < count; ++i) if (legal[i] == action_id) return 1;
    return 0;
}

HyrAiStatus hyr_ai_admit_proposal(
    const HyrAiProposal *proposal, uint64_t current_tick, HyrHandle actor,
    const uint32_t *legal_action_ids, size_t legal_action_count,
    uint32_t fallback_action_id, HyrAiDecision *out_decision) {
    size_t i;
    HyrAiStatus rejection = HYR_AI_REJECTED;

    if (legal_action_ids == NULL || legal_action_count == 0u || legal_action_count > 256u ||
        actor.world_id == 0u || actor.generation == 0u || fallback_action_id == 0u ||
        out_decision == NULL ||
        !legal_action_contains(legal_action_ids, legal_action_count, fallback_action_id)) {
        return HYR_AI_INVALID;
    }
    for (i = 0u; i < legal_action_count; ++i) {
        size_t j;
        if (legal_action_ids[i] == 0u) return HYR_AI_INVALID;
        for (j = i + 1u; j < legal_action_count; ++j) {
            if (legal_action_ids[i] == legal_action_ids[j]) return HYR_AI_INVALID;
        }
    }

    if (proposal != NULL) {
        if (proposal->schema_version != HYR_AI_SCHEMA_VERSION) rejection = HYR_AI_INVALID;
        else if (proposal->actor.world_id != actor.world_id ||
                 proposal->actor.index != actor.index ||
                 proposal->actor.generation != actor.generation) rejection = HYR_AI_STALE;
        else if (proposal->target_tick != current_tick) rejection = HYR_AI_STALE;
        else if (!legal_action_contains(legal_action_ids, legal_action_count, proposal->action_id)) {
            rejection = HYR_AI_REJECTED;
        } else {
            out_decision->action_id = proposal->action_id;
            out_decision->used_fallback = 0u;
            out_decision->proposal_status = HYR_AI_OK;
            return HYR_AI_OK;
        }
    }

    out_decision->action_id = fallback_action_id;
    out_decision->used_fallback = 1u;
    out_decision->proposal_status = rejection;
    return HYR_AI_OK;
}

static uint32_t nav_heuristic(uint32_t left, uint32_t right, uint32_t width) {
    uint32_t lx = left % width;
    uint32_t ly = left / width;
    uint32_t rx = right % width;
    uint32_t ry = right / width;
    uint32_t dx = lx > rx ? lx - rx : rx - lx;
    uint32_t dy = ly > ry ? ly - ry : ry - ly;
    return dx + dy;
}

HyrAiStatus hyr_nav_find_path(
    HyrNavGrid grid, uint32_t start, uint32_t goal, uint32_t expansion_budget,
    HyrNavScratch *scratch, uint16_t *out_path, size_t output_capacity,
    size_t *out_path_count) {
    uint32_t expansions = 0u;
    uint32_t current;
    uint32_t best_f;
    uint32_t best_h;
    uint32_t neighbors[4];
    uint16_t reverse_path[HYR_AI_MAX_NAV_CELLS];
    size_t reverse_count = 0u;
    size_t i;
    int reached = 0;

    if (grid.walkable == NULL || scratch == NULL || out_path_count == NULL ||
        grid.width == 0u || grid.height == 0u ||
        (uint64_t)grid.width * grid.height != (uint64_t)grid.cell_count ||
        grid.cell_count == 0u || grid.cell_count > (size_t)HYR_AI_MAX_NAV_CELLS ||
        start >= grid.cell_count || goal >= grid.cell_count || expansion_budget == 0u ||
        (output_capacity > 0u && out_path == NULL)) return HYR_AI_INVALID;
    for (i = 0u; i < grid.cell_count; ++i) {
        if (grid.walkable[i] > 1u) return HYR_AI_INVALID;
    }
    if (grid.walkable[start] == 0u || grid.walkable[goal] == 0u) return HYR_AI_NO_PLAN;

    for (i = 0u; i < grid.cell_count; ++i) {
        scratch->cost[i] = UINT32_MAX;
        scratch->parent[i] = NAV_NO_PARENT;
        scratch->open[i] = 0u;
        scratch->closed[i] = 0u;
    }
    scratch->cost[start] = 0u;
    scratch->open[start] = 1u;

    while (expansions < expansion_budget) {
        current = UINT32_MAX;
        best_f = UINT32_MAX;
        best_h = UINT32_MAX;
        for (i = 0u; i < grid.cell_count; ++i) {
            uint32_t h;
            uint32_t f;
            if (scratch->open[i] == 0u) continue;
            h = nav_heuristic((uint32_t)i, goal, grid.width);
            if (scratch->cost[i] > UINT32_MAX - h) continue;
            f = scratch->cost[i] + h;
            if (f < best_f || (f == best_f &&
                (h < best_h || (h == best_h && (uint32_t)i < current)))) {
                current = (uint32_t)i;
                best_f = f;
                best_h = h;
            }
        }
        if (current == UINT32_MAX) break;
        scratch->open[current] = 0u;
        scratch->closed[current] = 1u;
        ++expansions;
        if (current == goal) {
            reached = 1;
            break;
        }

        neighbors[0] = current >= grid.width ? current - grid.width : UINT32_MAX;
        neighbors[1] = current % grid.width > 0u ? current - 1u : UINT32_MAX;
        neighbors[2] = current % grid.width + 1u < grid.width ? current + 1u : UINT32_MAX;
        neighbors[3] = current + grid.width < grid.cell_count ? current + grid.width : UINT32_MAX;
        for (i = 0u; i < 4u; ++i) {
            uint32_t next = neighbors[i];
            uint32_t candidate_cost;
            if (next == UINT32_MAX || grid.walkable[next] == 0u || scratch->closed[next] != 0u) continue;
            candidate_cost = scratch->cost[current] + 1u;
            if (candidate_cost < scratch->cost[next] ||
                (candidate_cost == scratch->cost[next] && current < scratch->parent[next])) {
                scratch->cost[next] = candidate_cost;
                scratch->parent[next] = (uint16_t)current;
                scratch->open[next] = 1u;
            }
        }
    }

    if (!reached) {
        for (i = 0u; i < grid.cell_count; ++i) {
            if (scratch->open[i] != 0u) return HYR_AI_BUDGET_EXCEEDED;
        }
        return HYR_AI_NO_PLAN;
    }

    current = goal;
    for (;;) {
        if (reverse_count >= grid.cell_count) return HYR_AI_INVALID;
        reverse_path[reverse_count++] = (uint16_t)current;
        if (current == start) break;
        if (scratch->parent[current] == NAV_NO_PARENT) return HYR_AI_INVALID;
        current = scratch->parent[current];
    }
    *out_path_count = reverse_count;
    if (output_capacity < reverse_count) return HYR_AI_BUFFER_SMALL;
    for (i = 0u; i < reverse_count; ++i) out_path[i] = reverse_path[reverse_count - i - 1u];
    return HYR_AI_OK;
}
