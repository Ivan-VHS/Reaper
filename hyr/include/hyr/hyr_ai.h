#ifndef HYR_AI_H
#define HYR_AI_H

#include "hyr/hyr.h"
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYR_AI_MAX_BT_NODES 64u
#define HYR_AI_MAX_GOAP_ACTIONS 32u
#define HYR_AI_MAX_GOAP_STATES 256u
#define HYR_AI_MAX_NAV_CELLS 4096u
#define HYR_AI_MAX_AGENTS 128u
#define HYR_AI_MAX_UTILITY_OPTIONS 256u
#define HYR_AI_SCHEMA_VERSION 1u
#define HYR_AI_NONE UINT32_MAX

typedef enum HyrAiStatus {
    HYR_AI_OK = 0,
    HYR_AI_INVALID,
    HYR_AI_CAPACITY,
    HYR_AI_BUFFER_SMALL,
    HYR_AI_NO_PLAN,
    HYR_AI_BUDGET_EXCEEDED,
    HYR_AI_STALE,
    HYR_AI_REJECTED
} HyrAiStatus;

typedef enum HyrBehaviorKind {
    HYR_BT_SEQUENCE = 1,
    HYR_BT_SELECTOR = 2,
    HYR_BT_INVERTER = 3,
    HYR_BT_CONDITION = 4,
    HYR_BT_ACTION = 5
} HyrBehaviorKind;

typedef enum HyrBehaviorResult {
    HYR_BT_FAILURE = 0,
    HYR_BT_SUCCESS = 1,
    HYR_BT_RUNNING = 2
} HyrBehaviorResult;

typedef struct HyrBehaviorNode {
    uint32_t kind;
    uint32_t left;
    uint32_t right;
    uint32_t leaf_id;
} HyrBehaviorNode;

typedef struct HyrAiContext {
    uint64_t tick;
    HyrHandle actor;
    uint64_t facts;
} HyrAiContext;

typedef HyrBehaviorResult (*HyrBehaviorLeafFn)(
    void *user_data, const HyrAiContext *context, uint32_t leaf_id);

/* Flat, caller-owned behavior graph. Cycles, invalid arity and bad references fail closed. */
HyrAiStatus hyr_bt_validate(
    const HyrBehaviorNode *nodes, size_t node_count, uint32_t root);
HyrAiStatus hyr_bt_tick(
    const HyrBehaviorNode *nodes,
    size_t node_count,
    uint32_t root,
    const HyrAiContext *context,
    HyrBehaviorLeafFn leaf,
    void *user_data,
    uint32_t visit_budget,
    HyrBehaviorResult *out_result,
    uint32_t *out_visits);

typedef struct HyrGoapAction {
    uint32_t action_id;
    uint64_t require_facts;
    uint64_t forbid_facts;
    uint64_t add_facts;
    uint64_t remove_facts;
    uint16_t cost;
    uint16_t reserved;
} HyrGoapAction;

typedef struct HyrGoapGoal {
    uint64_t require_facts;
    uint64_t forbid_facts;
} HyrGoapGoal;

typedef struct HyrGoapScratch {
    uint64_t states[HYR_AI_MAX_GOAP_STATES];
    uint32_t costs[HYR_AI_MAX_GOAP_STATES];
    uint16_t parents[HYR_AI_MAX_GOAP_STATES];
    uint16_t parent_actions[HYR_AI_MAX_GOAP_STATES];
    uint8_t flags[HYR_AI_MAX_GOAP_STATES];
    size_t count;
} HyrGoapScratch;

/* Actions must have unique, ascending IDs and positive costs. The plan is the
 * minimum-cost sequence found within max_expansions; ties are deterministic. */
HyrAiStatus hyr_goap_plan(
    uint64_t initial_facts,
    HyrGoapGoal goal,
    const HyrGoapAction *actions,
    size_t action_count,
    uint32_t max_expansions,
    HyrGoapScratch *scratch,
    uint32_t *out_action_ids,
    size_t output_capacity,
    size_t *out_action_count);

typedef struct HyrUtilityOption {
    uint32_t action_id;
    int32_t score_q16;
    uint32_t enabled;
} HyrUtilityOption;

/* Highest score wins; ties choose the lowest stable action ID. */
HyrAiStatus hyr_utility_choose(
    const HyrUtilityOption *options,
    size_t option_count,
    uint32_t *out_action_id,
    int32_t *out_score_q16);

typedef struct HyrAiAgentSlot {
    uint32_t agent_id;
    uint32_t generation;
    uint64_t next_decision_tick;
    uint32_t enabled;
} HyrAiAgentSlot;

/* Round-robin decision admission. One slot is selected at most once per call. */
HyrAiStatus hyr_ai_schedule(
    const HyrAiAgentSlot *agents,
    size_t agent_count,
    uint64_t tick,
    size_t cursor,
    size_t decision_budget,
    size_t *out_indices,
    size_t output_capacity,
    size_t *out_count,
    size_t *out_next_cursor);

typedef struct HyrAiProposal {
    uint32_t schema_version;
    uint32_t action_id;
    uint64_t target_tick;
    HyrHandle actor;
} HyrAiProposal;

typedef struct HyrAiDecision {
    uint32_t action_id;
    uint32_t used_fallback;
    HyrAiStatus proposal_status;
} HyrAiDecision;

/* LLM/RL providers may submit only an action candidate. This function checks
 * actor generation, exact tick and legal-action membership. Rejection uses the
 * deterministic fallback, which must itself be in the legal-action set. */
HyrAiStatus hyr_ai_admit_proposal(
    const HyrAiProposal *proposal,
    uint64_t current_tick,
    HyrHandle actor,
    const uint32_t *legal_action_ids,
    size_t legal_action_count,
    uint32_t fallback_action_id,
    HyrAiDecision *out_decision);

typedef struct HyrNavGrid {
    const uint8_t *walkable;
    size_t cell_count;
    uint32_t width;
    uint32_t height;
} HyrNavGrid;

typedef struct HyrNavScratch {
    uint32_t cost[HYR_AI_MAX_NAV_CELLS];
    uint16_t parent[HYR_AI_MAX_NAV_CELLS];
    uint8_t open[HYR_AI_MAX_NAV_CELLS];
    uint8_t closed[HYR_AI_MAX_NAV_CELLS];
} HyrNavScratch;

/* Deterministic four-way A*. Grid values are 0=blocked, 1=walkable; output
 * contains row-major cell IDs from start through goal, inclusive. */
HyrAiStatus hyr_nav_find_path(
    HyrNavGrid grid,
    uint32_t start,
    uint32_t goal,
    uint32_t expansion_budget,
    HyrNavScratch *scratch,
    uint16_t *out_path,
    size_t output_capacity,
    size_t *out_path_count);

#ifdef __cplusplus
}
#endif
#endif
