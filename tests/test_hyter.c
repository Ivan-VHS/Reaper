#include "reaper/hyter.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Fixture {
    HyterWorkspace workspace;
    size_t *order;
    size_t *scratch;
    size_t *queue;
    size_t *edge_heads;
    size_t *edge_next;
    size_t *fold_slots;
    uint32_t *degrees;
    uint8_t *reachable;
    HyterDecision *decisions;
} Fixture;

static Fixture fixture_create(size_t nodes, size_t bridges) {
    Fixture fixture;
    const size_t fold_capacity = nodes * 2u + 1u;
    memset(&fixture, 0, sizeof(fixture));
    fixture.order = (size_t *)calloc(nodes == 0u ? 1u : nodes, sizeof(size_t));
    fixture.scratch = (size_t *)calloc(nodes == 0u ? 1u : nodes, sizeof(size_t));
    fixture.queue = (size_t *)calloc((nodes == 0u ? 1u : nodes) > bridges ? (nodes == 0u ? 1u : nodes) : (bridges == 0u ? 1u : bridges), sizeof(size_t));
    fixture.edge_heads = (size_t *)calloc(nodes == 0u ? 1u : nodes, sizeof(size_t));
    fixture.edge_next = (size_t *)calloc(bridges == 0u ? 1u : bridges, sizeof(size_t));
    fixture.fold_slots = (size_t *)calloc(fold_capacity, sizeof(size_t));
    fixture.degrees = (uint32_t *)calloc(nodes == 0u ? 1u : nodes, sizeof(uint32_t));
    fixture.reachable = (uint8_t *)calloc(nodes == 0u ? 1u : nodes, sizeof(uint8_t));
    fixture.decisions = (HyterDecision *)calloc(nodes == 0u ? 1u : nodes, sizeof(HyterDecision));
    assert(fixture.order != NULL && fixture.scratch != NULL && fixture.queue != NULL);
    assert(fixture.edge_heads != NULL && fixture.edge_next != NULL);
    assert(fixture.fold_slots != NULL && fixture.degrees != NULL);
    assert(fixture.reachable != NULL && fixture.decisions != NULL);
    fixture.workspace.capacity = nodes;
    fixture.workspace.bridge_capacity = bridges;
    fixture.workspace.order = fixture.order;
    fixture.workspace.scratch = fixture.scratch;
    fixture.workspace.queue = fixture.queue;
    fixture.workspace.edge_heads = fixture.edge_heads;
    fixture.workspace.edge_next = fixture.edge_next;
    fixture.workspace.fold_capacity = fold_capacity;
    fixture.workspace.fold_slots = fixture.fold_slots;
    fixture.workspace.bridge_degree = fixture.degrees;
    fixture.workspace.reachable = fixture.reachable;
    return fixture;
}

static void fixture_destroy(Fixture *fixture) {
    free(fixture->order);
    free(fixture->scratch);
    free(fixture->queue);
    free(fixture->edge_heads);
    free(fixture->edge_next);
    free(fixture->fold_slots);
    free(fixture->degrees);
    free(fixture->reachable);
    free(fixture->decisions);
}

static HyterStatus solve(
    Fixture *fixture, const HyterNode *nodes, size_t node_count,
    const HyterBridge *bridges, size_t bridge_count, size_t framework_count,
    uint32_t forbidden, size_t budget, size_t *out, HyterSummary *summary
) {
    return hyter_prune(nodes, node_count, bridges, bridge_count, framework_count,
                       forbidden, budget, &fixture->workspace,
                       fixture->decisions, out, node_count, summary);
}

static void l0_masks_domains_and_rejects_mandatory_conflicts(void) {
    HyterNode nodes[] = {
        { "rt::init", "router", "rt", "INIT", "a", 0u, 3u, 1u, 0u, 1u, 1u, 0u, 0u, HYTER_NODE_NORMAL },
        { "io::tap", "io", "io", "TICK", "b", 0u, 1u, 3u, 0u, 0u, 0u, 0u, 0u, HYTER_NODE_NORMAL }
    };
    Fixture fixture = fixture_create(2u, 0u);
    HyterSummary summary;
    size_t order[2];
    assert(solve(&fixture, nodes, 2u, NULL, 0u, 2u, 3u, 8u, order, &summary) == HYTER_OK);
    assert(fixture.decisions[1] == HYTER_DECISION_PRUNED_DOMAIN);
    nodes[1].mandatory = 1u;
    assert(solve(&fixture, nodes, 2u, NULL, 0u, 2u, 3u, 8u, order, &summary) == HYTER_ERR_DOMAIN_CONFLICT);
    fixture_destroy(&fixture);
}

static void five_frameworks_keep_disconnected_nodes_as_linear_leaves(void) {
    HyterNode nodes[] = {
        { "rt::init", "router", "rt", "INIT", "a", 0u, 5u, 1u, 0u, 1u, 1u, 0u, 0u, HYTER_NODE_NORMAL },
        { "kv::begin", "kv", "kv", "TICK", "b", 1u, 4u, 2u, 0u, 0u, 0u, 0u, 0u, HYTER_NODE_NORMAL },
        { "tr::tap", "trace", "tr", "TICK", "c", 2u, 1u, 4u, 0u, 0u, 0u, 0u, 0u, HYTER_NODE_NORMAL }
    };
    HyterBridge bridges[] = { { 0u, 1u } };
    Fixture fixture = fixture_create(3u, 1u);
    HyterSummary summary;
    size_t order[3];
    assert(solve(&fixture, nodes, 3u, bridges, 1u, 5u, 0u, 8u, order, &summary) == HYTER_OK);
    assert(fixture.decisions[2] == HYTER_DECISION_LINEAR_LEAF);
    assert(summary.linear_leaf_count == 1u);
    assert(summary.retained_count == 3u);
    fixture_destroy(&fixture);
}

static void idempotent_read_only_hooks_fold_in_canonical_order(void) {
    HyterNode nodes[] = {
        { "rt::read-z", "router", "rt", "TICK", "same", 1u, 1u, 1u, 0u, 0u, 0u, 1u, 1u, HYTER_NODE_NORMAL },
        { "rt::init", "router", "rt", "INIT", "root", 0u, 1u, 1u, 0u, 1u, 1u, 0u, 0u, HYTER_NODE_NORMAL },
        { "rt::read-a", "router", "rt", "TICK", "same", 1u, 2u, 1u, 0u, 0u, 0u, 1u, 1u, HYTER_NODE_NORMAL }
    };
    HyterBridge bridges[] = { { 1u, 0u }, { 1u, 2u } };
    Fixture fixture = fixture_create(3u, 2u);
    HyterSummary summary;
    size_t order[3];
    assert(solve(&fixture, nodes, 3u, bridges, 2u, 2u, 0u, 8u, order, &summary) == HYTER_OK);
    assert(fixture.decisions[0] == HYTER_DECISION_KEEP);
    assert(fixture.decisions[2] == HYTER_DECISION_FOLDED);
    assert(summary.folded_count == 1u);
    assert(nodes[order[1]].key[0] != '\0');
    fixture_destroy(&fixture);
}

static void budget_preserves_mandatory_and_prefers_high_weight(void) {
    HyterNode nodes[] = {
        { "root::init", "root", "root", "INIT", "a", 0u, 1u, 1u, 0u, 1u, 1u, 0u, 0u, HYTER_NODE_NORMAL },
        { "low::tap", "low", "low", "TICK", "b", 0u, 1u, 2u, 0u, 0u, 0u, 0u, 0u, HYTER_NODE_NORMAL },
        { "high::tap", "high", "high", "TICK", "c", 0u, 9u, 4u, 0u, 0u, 0u, 0u, 0u, HYTER_NODE_NORMAL }
    };
    HyterBridge bridges[] = { { 0u, 1u }, { 0u, 2u } };
    Fixture fixture = fixture_create(3u, 2u);
    HyterSummary summary;
    size_t order[3];
    assert(solve(&fixture, nodes, 3u, bridges, 2u, 3u, 0u, 2u, order, &summary) == HYTER_OK);
    assert(fixture.decisions[0] == HYTER_DECISION_KEEP);
    assert(fixture.decisions[2] == HYTER_DECISION_KEEP);
    assert(fixture.decisions[1] == HYTER_DECISION_PRUNED_BUDGET);
    assert(summary.budget_pruned_count == 1u);
    nodes[2].mandatory = 1u;
    assert(solve(&fixture, nodes, 3u, bridges, 2u, 3u, 0u, 1u, order, &summary) == HYTER_ERR_MANDATORY_BUDGET);
    nodes[2].mandatory = 0u;
    assert(solve(&fixture, nodes, 3u, bridges, 2u, 3u, 0u, 0u, order, &summary) == HYTER_ERR_ARGUMENT);
    fixture_destroy(&fixture);
}

static void reachability_and_dead_barrier_are_explicit(void) {
    HyterNode nodes[] = {
        { "root::init", "root", "root", "INIT", "a", 0u, 5u, 1u, 0u, 1u, 1u, 0u, 0u, HYTER_NODE_NORMAL },
        { "root::live", "root", "root", "TICK", "b", 0u, 3u, 1u, 0u, 0u, 0u, 0u, 0u, HYTER_NODE_NORMAL },
        { "must::barrier", "must", "must", "TICK", "c", 0u, 0u, 1u, 0u, 1u, 0u, 0u, 0u, HYTER_NODE_BARRIER },
        { "dead::barrier", "dead", "dead", "TICK", "d", 0u, 0u, 1u, 0u, 0u, 0u, 0u, 0u, HYTER_NODE_BARRIER },
        { "leaf::barrier", "leaf", "leaf", "WORK", "f", 0u, 0u, 1u, 0u, 0u, 0u, 0u, 0u, HYTER_NODE_BARRIER },
        { "lost::node", "lost", "lost", "FLUSH", "e", 1u, 0u, 1u, 0u, 0u, 0u, 0u, 0u, HYTER_NODE_NORMAL }
    };
    HyterBridge bridges[] = { { 0u, 1u } };
    Fixture fixture = fixture_create(6u, 1u);
    HyterSummary summary;
    size_t order[6];
    assert(solve(&fixture, nodes, 6u, bridges, 1u, 4u, 0u, 8u, order, &summary) == HYTER_OK);
    assert(fixture.decisions[2] == HYTER_DECISION_KEEP);
    assert(fixture.decisions[3] == HYTER_DECISION_DEAD_BARRIER);
    assert(fixture.decisions[4] == HYTER_DECISION_DEAD_BARRIER);
    assert(fixture.decisions[5] == HYTER_DECISION_UNREACHABLE);
    assert(summary.dead_barrier_count == 2u);
    assert(summary.unreachable_count == 1u);
    assert(summary.retained_count == 3u);
    fixture_destroy(&fixture);
}

static void duplicate_isolated_hooks_fold_to_one_linear_leaf(void) {
    HyterNode nodes[] = {
        { "root::init", "root", "root", "INIT", "root-digest", 0u, 100u, 1u, 0u, 1u, 1u, 0u, 0u, HYTER_NODE_NORMAL },
        { "trace::hook-a", "trace", "trace", "WORK", "same-digest", 1u, 2u, 2u, 0u, 0u, 0u, 1u, 1u, HYTER_NODE_NORMAL },
        { "trace::hook-b", "trace", "trace", "WORK", "same-digest", 1u, 3u, 2u, 0u, 0u, 0u, 1u, 1u, HYTER_NODE_NORMAL }
    };
    Fixture fixture = fixture_create(3u, 0u);
    HyterSummary summary;
    size_t order[3];
    assert(solve(&fixture, nodes, 3u, NULL, 0u, 5u, 0u, 8u, order, &summary) == HYTER_OK);
    assert(fixture.decisions[1] == HYTER_DECISION_LINEAR_LEAF);
    assert(fixture.decisions[2] == HYTER_DECISION_FOLDED);
    assert(summary.linear_leaf_count == 1u);
    assert(summary.folded_count == 1u);
    assert(summary.retained_count == 2u);
    fixture_destroy(&fixture);
}

static void malformed_bridges_and_missing_roots_fail_closed(void) {
    HyterNode nodes[] = {
        { "root::a", "root", "root", "WORK", "a", 0u, 1u, 1u, 0u, 0u, 0u, 0u, 0u, HYTER_NODE_NORMAL }
    };
    HyterBridge invalid[] = { { 0u, 1u } };
    Fixture fixture = fixture_create(1u, 1u);
    HyterSummary summary;
    size_t order[1];
    assert(solve(&fixture, nodes, 1u, invalid, 1u, 1u, 0u, 1u, order, &summary) == HYTER_ERR_ARGUMENT);
    assert(solve(&fixture, nodes, 1u, NULL, 0u, 1u, 0u, 1u, order, &summary) == HYTER_ERR_NO_ROOT);
    HyterNode disconnected_mandatory[] = {
        { "root::init", "root", "root", "INIT", "a", 0u, 1u, 1u, 0u, 1u, 1u, 0u, 0u, HYTER_NODE_NORMAL },
        { "must::commit", "must", "must", "FLUSH", "b", 1u, 1u, 1u, 0u, 1u, 0u, 0u, 0u, HYTER_NODE_NORMAL }
    };
    Fixture mandatory_fixture = fixture_create(2u, 0u);
    size_t mandatory_order[2];
    assert(solve(&mandatory_fixture, disconnected_mandatory, 2u, NULL, 0u,
                 2u, 0u, 2u, mandatory_order, &summary) ==
           HYTER_ERR_MANDATORY_UNREACHABLE);
    assert(strcmp(hyter_status_name(HYTER_ERR_MANDATORY_UNREACHABLE),
                  "mandatory_node_unreachable") == 0);
    fixture_destroy(&mandatory_fixture);
    fixture_destroy(&fixture);
}

static void canonical_order_is_independent_of_input_order(void) {
    HyterNode nodes[] = {
        { "z::last", "z", "z", "TICK", "z", 2u, 3u, 1u, 0u, 0u, 0u, 0u, 0u, HYTER_NODE_NORMAL },
        { "a::root", "a", "a", "INIT", "a", 0u, 1u, 1u, 0u, 1u, 1u, 0u, 0u, HYTER_NODE_NORMAL },
        { "b::middle", "b", "b", "TICK", "b", 1u, 2u, 1u, 0u, 0u, 0u, 0u, 0u, HYTER_NODE_NORMAL }
    };
    HyterBridge bridges[] = { { 1u, 0u }, { 1u, 2u } };
    Fixture fixture = fixture_create(3u, 2u);
    HyterSummary summary;
    size_t order[3];
    assert(solve(&fixture, nodes, 3u, bridges, 2u, 3u, 0u, 8u, order, &summary) == HYTER_OK);
    assert(strcmp(nodes[order[0]].key, "a::root") == 0);
    assert(strcmp(nodes[order[1]].key, "b::middle") == 0);
    assert(strcmp(nodes[order[2]].key, "z::last") == 0);
    fixture_destroy(&fixture);
}

int main(void) {
    l0_masks_domains_and_rejects_mandatory_conflicts();
    five_frameworks_keep_disconnected_nodes_as_linear_leaves();
    idempotent_read_only_hooks_fold_in_canonical_order();
    budget_preserves_mandatory_and_prefers_high_weight();
    reachability_and_dead_barrier_are_explicit();
    malformed_bridges_and_missing_roots_fail_closed();
    duplicate_isolated_hooks_fold_to_one_linear_leaf();
    canonical_order_is_independent_of_input_order();
    puts("Hyter C17 core: 8 test groups passed");
    return 0;
}
