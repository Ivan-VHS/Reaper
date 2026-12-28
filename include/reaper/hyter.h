#ifndef REAPER_HYTER_H
#define REAPER_HYTER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HYTER_MAX_FRAMEWORKS 64u
#define HYTER_MAX_NODES 65536u
#define HYTER_MAX_BRIDGES 262144u

typedef enum HyterStatus {
    HYTER_OK = 0,
    HYTER_ERR_ARGUMENT,
    HYTER_ERR_LIMIT,
    HYTER_ERR_WORKSPACE,
    HYTER_ERR_DOMAIN_CONFLICT,
    HYTER_ERR_MANDATORY_BUDGET,
    HYTER_ERR_NO_ROOT,
    HYTER_ERR_MANDATORY_UNREACHABLE,
    HYTER_ERR_OVERFLOW
} HyterStatus;

typedef enum HyterDecision {
    HYTER_DECISION_PENDING = 0,
    HYTER_DECISION_KEEP,
    HYTER_DECISION_LINEAR_LEAF,
    HYTER_DECISION_PRUNED_DOMAIN,
    HYTER_DECISION_FOLDED,
    HYTER_DECISION_PRUNED_BUDGET,
    HYTER_DECISION_UNREACHABLE,
    HYTER_DECISION_DEAD_BARRIER
} HyterDecision;

typedef enum HyterNodeKind {
    HYTER_NODE_NORMAL = 0,
    HYTER_NODE_BARRIER
} HyterNodeKind;

typedef struct HyterNode {
    /* domain_mask uses one bit per declared domain; a node is blocked when
     * every bit in forbidden_domain_mask is present. */
    const char *key;
    const char *framework_id;
    const char *namespace_name;
    const char *phase;
    const char *digest;
    uint32_t tier;
    uint32_t bridge_weight;
    uint32_t domain_mask;
    uint32_t effects_mask;
    uint8_t mandatory;
    uint8_t root;
    uint8_t read_only;
    uint8_t side_effect_free;
    HyterNodeKind kind;
} HyterNode;

typedef struct HyterBridge {
    size_t from_index;
    size_t to_index;
} HyterBridge;

typedef struct HyterWorkspace {
    size_t capacity;
    size_t bridge_capacity;
    size_t *order;
    size_t *scratch;
    size_t *queue;
    size_t *edge_heads;
    size_t *edge_next;
    size_t fold_capacity;
    size_t *fold_slots;
    uint32_t *bridge_degree;
    uint8_t *reachable;
} HyterWorkspace;

typedef struct HyterSummary {
    size_t retained_count;
    size_t pruned_domain_count;
    size_t folded_count;
    size_t budget_pruned_count;
    size_t unreachable_count;
    size_t dead_barrier_count;
    size_t linear_leaf_count;
} HyterSummary;

/* All scratch storage is caller-owned. order, scratch, queue, edge_heads,
 * bridge_degree and reachable each need node_count entries; edge_next needs
 * bridge_count entries; fold_slots needs at least 2 * node_count + 1.
 * The compiler can reuse one workspace across plans. No allocation/global
 * state occurs inside this routine. Bridge DAG validation remains a caller
 * precondition; Hyter's manifest loader verifies it before planning. */
HyterStatus hyter_prune(
    const HyterNode *nodes,
    size_t node_count,
    const HyterBridge *bridges,
    size_t bridge_count,
    size_t framework_count,
    uint32_t forbidden_domain_mask,
    size_t max_tensor_steps,
    HyterWorkspace *workspace,
    HyterDecision *decisions,
    size_t *ordered_node_indices,
    size_t ordered_capacity,
    HyterSummary *summary
);

const char *hyter_status_name(HyterStatus status);
const char *hyter_decision_name(HyterDecision decision);

#ifdef __cplusplus
}
#endif

#endif
