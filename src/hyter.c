#include "reaper/hyter.h"

#include <string.h>

#define HYTER_NO_EDGE ((size_t)-1)

static int compare_text(const char *left, const char *right) {
    if (left == NULL) return right == NULL ? 0 : -1;
    if (right == NULL) return 1;
    return strcmp(left, right);
}

static int canonical_compare(const HyterNode *left, const HyterNode *right) {
    int result = compare_text(left->phase, right->phase);
    if (result != 0) return result;
    if (left->tier != right->tier) return left->tier < right->tier ? -1 : 1;
    if (left->bridge_weight != right->bridge_weight)
        return left->bridge_weight < right->bridge_weight ? -1 : 1;
    result = compare_text(left->namespace_name, right->namespace_name);
    if (result != 0) return result;
    return compare_text(left->key, right->key);
}

static int budget_compare(const HyterNode *left, const HyterNode *right) {
    if (left->bridge_weight != right->bridge_weight)
        return left->bridge_weight > right->bridge_weight ? -1 : 1;
    return canonical_compare(left, right);
}

typedef int (*HyterIndexCompare)(const HyterNode *, const HyterNode *);

static void stable_sort_indices(
    size_t *indices,
    size_t *scratch,
    size_t count,
    const HyterNode *nodes,
    HyterIndexCompare compare
) {
    size_t width;
    for (width = 1u; width < count; width *= 2u) {
        size_t start;
        for (start = 0u; start < count; start += width * 2u) {
            const size_t middle = start + width < count ? start + width : count;
            const size_t end = middle + width < count ? middle + width : count;
            size_t left = start;
            size_t right = middle;
            size_t output = start;

            while (left < middle && right < end) {
                if (compare(&nodes[indices[left]], &nodes[indices[right]]) <= 0)
                    scratch[output++] = indices[left++];
                else
                    scratch[output++] = indices[right++];
            }
            while (left < middle) scratch[output++] = indices[left++];
            while (right < end) scratch[output++] = indices[right++];
        }
        memcpy(indices, scratch, count * sizeof(*indices));
        if (width > count / 2u) break;
    }
}

static uint64_t fold_hash(const HyterNode *node) {
    const char *parts[3] = {
        node->namespace_name, node->phase, node->digest
    };
    uint64_t hash = UINT64_C(14695981039346656037);
    size_t part;
    for (part = 0u; part < 3u; ++part) {
        const unsigned char *cursor = (const unsigned char *)parts[part];
        while (*cursor != 0u) {
            hash ^= (uint64_t)*cursor++;
            hash *= UINT64_C(1099511628211);
        }
        hash ^= UINT64_C(255);
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

static int fold_equal(const HyterNode *left, const HyterNode *right) {
    return left->read_only != 0u && right->read_only != 0u &&
           left->side_effect_free != 0u && right->side_effect_free != 0u &&
           left->effects_mask == 0u && right->effects_mask == 0u &&
           compare_text(left->namespace_name, right->namespace_name) == 0 &&
           compare_text(left->phase, right->phase) == 0 &&
           compare_text(left->digest, right->digest) == 0;
}

static int is_root(const HyterNode *node) {
    return node->root != 0u ||
           strcmp(node->phase, "INIT") == 0 ||
           strcmp(node->phase, "TICK") == 0;
}

static int workspace_valid(
    const HyterWorkspace *workspace,
    size_t node_count,
    size_t bridge_count
) {
    size_t needed_fold;
    if (workspace == NULL || workspace->capacity < node_count ||
        workspace->bridge_capacity < bridge_count ||
        workspace->order == NULL || workspace->scratch == NULL ||
        workspace->queue == NULL || workspace->edge_heads == NULL ||
        workspace->edge_next == NULL || workspace->bridge_degree == NULL ||
        workspace->reachable == NULL) return 0;
    if (node_count > (SIZE_MAX - 1u) / 2u) return 0;
    needed_fold = node_count * 2u + 1u;
    return workspace->fold_slots != NULL &&
           workspace->fold_capacity >= needed_fold &&
           workspace->fold_capacity <= SIZE_MAX / sizeof(*workspace->fold_slots);
}

static void clear_summary(HyterSummary *summary) {
    memset(summary, 0, sizeof(*summary));
}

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
) {
    size_t index;
    size_t mandatory_count = 0u;
    size_t optional_count = 0u;
    size_t queue_head = 0u;
    size_t queue_tail = 0u;
    size_t retained = 0u;
    size_t roots = 0u;

    if (summary != NULL) clear_summary(summary);
    if ((node_count > 0u && (nodes == NULL || decisions == NULL ||
                            ordered_node_indices == NULL)) ||
        (bridge_count > 0u && bridges == NULL) ||
        framework_count > HYTER_MAX_FRAMEWORKS ||
        node_count > HYTER_MAX_NODES ||
        bridge_count > HYTER_MAX_BRIDGES) return HYTER_ERR_ARGUMENT;
    if (node_count == 0u) return HYTER_OK;
    if (framework_count == 0u || max_tensor_steps == 0u ||
        ordered_capacity < node_count) return HYTER_ERR_ARGUMENT;
    if (!workspace_valid(workspace, node_count, bridge_count))
        return HYTER_ERR_WORKSPACE;

    for (index = 0u; index < node_count; ++index) {
        if (nodes[index].key == NULL || nodes[index].framework_id == NULL ||
            nodes[index].namespace_name == NULL || nodes[index].phase == NULL ||
            nodes[index].digest == NULL || nodes[index].key[0] == '\0' ||
            nodes[index].framework_id[0] == '\0' ||
            nodes[index].namespace_name[0] == '\0' ||
            nodes[index].phase[0] == '\0' ||
            (nodes[index].mandatory > 1u) || (nodes[index].root > 1u) ||
            (nodes[index].read_only > 1u) ||
            (nodes[index].side_effect_free > 1u) ||
            (nodes[index].kind != HYTER_NODE_NORMAL &&
             nodes[index].kind != HYTER_NODE_BARRIER))
            return HYTER_ERR_ARGUMENT;
        decisions[index] = HYTER_DECISION_PENDING;
        workspace->bridge_degree[index] = 0u;
        workspace->edge_heads[index] = HYTER_NO_EDGE;
        workspace->reachable[index] = 0u;
        workspace->order[index] = index;
    }

    for (index = 0u; index < bridge_count; ++index) {
        const size_t from = bridges[index].from_index;
        const size_t to = bridges[index].to_index;
        if (from >= node_count || to >= node_count || from == to)
            return HYTER_ERR_ARGUMENT;
        if (workspace->bridge_degree[from] == UINT32_MAX ||
            workspace->bridge_degree[to] == UINT32_MAX)
            return HYTER_ERR_OVERFLOW;
        workspace->bridge_degree[from]++;
        workspace->bridge_degree[to]++;
        workspace->edge_next[index] = workspace->edge_heads[from];
        workspace->edge_heads[from] = index;
    }

    stable_sort_indices(workspace->order, workspace->scratch, node_count,
                        nodes, canonical_compare);

    /* L0: a mandatory node that violates a domain rule is a hard error. */
    for (index = 0u; index < node_count; ++index) {
        const size_t node_index = workspace->order[index];
        const HyterNode *node = &nodes[node_index];
        if (forbidden_domain_mask != 0u &&
            (node->domain_mask & forbidden_domain_mask) == forbidden_domain_mask) {
            if (node->mandatory != 0u) return HYTER_ERR_DOMAIN_CONFLICT;
            decisions[node_index] = HYTER_DECISION_PRUNED_DOMAIN;
            if (summary != NULL) summary->pruned_domain_count++;
            continue;
        }

        if (framework_count >= 5u && workspace->bridge_degree[node_index] == 0u &&
            node->mandatory == 0u) {
            decisions[node_index] = HYTER_DECISION_LINEAR_LEAF;
        }
    }

    /* L2: the canonical first occurrence owns an idempotent read-only hook. */
    memset(workspace->fold_slots, 0,
           workspace->fold_capacity * sizeof(*workspace->fold_slots));
    for (index = 0u; index < node_count; ++index) {
        const size_t node_index = workspace->order[index];
        const HyterNode *node = &nodes[node_index];
        size_t slot;
        size_t probe;
        if ((decisions[node_index] != HYTER_DECISION_PENDING &&
             decisions[node_index] != HYTER_DECISION_LINEAR_LEAF) ||
            node->read_only == 0u || node->side_effect_free == 0u ||
            node->effects_mask != 0u) continue;

        slot = (size_t)(fold_hash(node) % (uint64_t)workspace->fold_capacity);
        for (probe = 0u; probe < workspace->fold_capacity; ++probe) {
            const size_t stored = workspace->fold_slots[slot];
            if (stored == 0u) {
                workspace->fold_slots[slot] = node_index + 1u;
                break;
            }
            if (fold_equal(node, &nodes[stored - 1u])) {
                decisions[node_index] = HYTER_DECISION_FOLDED;
                if (summary != NULL) summary->folded_count++;
                break;
            }
            slot++;
            if (slot == workspace->fold_capacity) slot = 0u;
        }
        if (probe == workspace->fold_capacity) return HYTER_ERR_LIMIT;
    }

    /* L3: mandatory steps are never budget-pruned. */
    for (index = 0u; index < node_count; ++index) {
        const size_t node_index = workspace->order[index];
        if (decisions[node_index] == HYTER_DECISION_PRUNED_DOMAIN ||
            decisions[node_index] == HYTER_DECISION_FOLDED) continue;
        if (nodes[node_index].mandatory != 0u) {
            decisions[node_index] = HYTER_DECISION_KEEP;
            mandatory_count++;
        } else {
            workspace->scratch[optional_count++] = node_index;
        }
    }
    if (mandatory_count > max_tensor_steps) return HYTER_ERR_MANDATORY_BUDGET;

    stable_sort_indices(workspace->scratch, workspace->queue, optional_count,
                        nodes, budget_compare);
    retained = mandatory_count;
    for (index = 0u; index < optional_count; ++index) {
        const size_t node_index = workspace->scratch[index];
        if (retained < max_tensor_steps) {
            if (decisions[node_index] == HYTER_DECISION_LINEAR_LEAF) {
                /* Preserve linear leaves as explicit serial steps. */
            } else {
                decisions[node_index] = HYTER_DECISION_KEEP;
            }
            retained++;
        } else {
            decisions[node_index] = HYTER_DECISION_PRUNED_BUDGET;
            if (summary != NULL) summary->budget_pruned_count++;
        }
    }

    /* L4: roots are INIT/TICK nodes or nodes explicitly marked as roots. */
    for (index = 0u; index < node_count; ++index) {
        const size_t node_index = workspace->order[index];
        if ((decisions[node_index] == HYTER_DECISION_KEEP ||
             decisions[node_index] == HYTER_DECISION_LINEAR_LEAF) &&
            is_root(&nodes[node_index])) {
            workspace->reachable[node_index] = 1u;
            workspace->queue[queue_tail++] = node_index;
            roots++;
        }
    }
    if (roots == 0u) return HYTER_ERR_NO_ROOT;

    while (queue_head < queue_tail) {
        const size_t from = workspace->queue[queue_head++];
        size_t edge = workspace->edge_heads[from];
        while (edge != HYTER_NO_EDGE) {
            const size_t to = bridges[edge].to_index;
            if (decisions[to] == HYTER_DECISION_KEEP &&
                workspace->reachable[to] == 0u) {
                workspace->reachable[to] = 1u;
                if (queue_tail >= node_count) return HYTER_ERR_LIMIT;
                workspace->queue[queue_tail++] = to;
            }
            edge = workspace->edge_next[edge];
        }
    }

    retained = 0u;
    for (index = 0u; index < node_count; ++index) {
        const size_t node_index = workspace->order[index];
        if ((decisions[node_index] == HYTER_DECISION_KEEP ||
             decisions[node_index] == HYTER_DECISION_LINEAR_LEAF) &&
            nodes[node_index].mandatory == 0u &&
            nodes[node_index].kind == HYTER_NODE_BARRIER &&
            workspace->bridge_degree[node_index] == 0u) {
            decisions[node_index] = HYTER_DECISION_DEAD_BARRIER;
            if (summary != NULL) summary->dead_barrier_count++;
        } else if (decisions[node_index] == HYTER_DECISION_KEEP &&
                   workspace->reachable[node_index] == 0u) {
            if (nodes[node_index].mandatory != 0u)
                return HYTER_ERR_MANDATORY_UNREACHABLE;
            decisions[node_index] = HYTER_DECISION_UNREACHABLE;
            if (summary != NULL) summary->unreachable_count++;
        }
        if (decisions[node_index] == HYTER_DECISION_KEEP ||
            decisions[node_index] == HYTER_DECISION_LINEAR_LEAF) {
            ordered_node_indices[retained++] = node_index;
            if (decisions[node_index] == HYTER_DECISION_LINEAR_LEAF &&
                summary != NULL) summary->linear_leaf_count++;
        }
    }

    if (summary != NULL) summary->retained_count = retained;
    return HYTER_OK;
}

const char *hyter_status_name(HyterStatus status) {
    switch (status) {
        case HYTER_OK: return "ok";
        case HYTER_ERR_ARGUMENT: return "invalid_argument";
        case HYTER_ERR_LIMIT: return "resource_limit";
        case HYTER_ERR_WORKSPACE: return "insufficient_workspace";
        case HYTER_ERR_DOMAIN_CONFLICT: return "mandatory_domain_conflict";
        case HYTER_ERR_MANDATORY_BUDGET: return "mandatory_budget_exceeded";
        case HYTER_ERR_NO_ROOT: return "missing_lifecycle_root";
        case HYTER_ERR_MANDATORY_UNREACHABLE: return "mandatory_node_unreachable";
        case HYTER_ERR_OVERFLOW: return "counter_overflow";
        default: return "unknown_status";
    }
}

const char *hyter_decision_name(HyterDecision decision) {
    switch (decision) {
        case HYTER_DECISION_PENDING: return "pending";
        case HYTER_DECISION_KEEP: return "keep";
        case HYTER_DECISION_LINEAR_LEAF: return "linear_leaf";
        case HYTER_DECISION_PRUNED_DOMAIN: return "domain_mask";
        case HYTER_DECISION_FOLDED: return "idempotence_fold";
        case HYTER_DECISION_PRUNED_BUDGET: return "budget_cap";
        case HYTER_DECISION_UNREACHABLE: return "unreachable";
        case HYTER_DECISION_DEAD_BARRIER: return "dead_barrier";
        default: return "unknown_decision";
    }
}
