#include "reaper/kaskad_cascade.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static ReaperKaskadWorkspace workspace;

static ReaperKaskadDomain ring_domain(
    uint64_t domain_id,
    uint64_t modulus,
    uint32_t max_iterations
) {
    return (ReaperKaskadDomain){
        domain_id,
        REAPER_KASKAD_DOMAIN_RING_ZM,
        modulus,
        1u,
        0u,
        max_iterations
    };
}

static void test_modular_domains_and_transfer(void) {
    ReaperKaskadError error;
    ReaperKaskadTransfer transfer = REAPER_KASKAD_TRANSFER_IDENTITY;
    ReaperKaskadDomain source = ring_domain(1u, 3u, 8u);
    ReaperKaskadDomain target = ring_domain(2u, 12u, 8u);
    uint64_t sum = 0u;

    assert(reaper_kaskad_domain_add(&source, 2u, 5u, &sum, &error));
    assert(sum == 1u);
    assert(reaper_kaskad_domain_compatible(
        &source, &target, &transfer, &error));
    assert(transfer == REAPER_KASKAD_TRANSFER_LIFT);

    assert(reaper_kaskad_domain_compatible(
        &target, &source, &transfer, &error));
    assert(transfer == REAPER_KASKAD_TRANSFER_PROJECT);

    target.modulus = 5u;
    assert(!reaper_kaskad_domain_compatible(
        &source, &target, &transfer, &error));
    assert(error.code == REAPER_KASKAD_ERROR_DOMAIN_INCOMPATIBLE);

    source.modulus = UINT64_MAX;
    assert(reaper_kaskad_domain_add(
        &source, UINT64_MAX - 3u, 9u, &sum, &error));
    assert(sum == 6u);
}

static void test_field_descriptor_is_explicit(void) {
    ReaperKaskadDomain field = {
        7u, REAPER_KASKAD_DOMAIN_FIELD_GF, 17u, 1u, 0u, 12u
    };
    ReaperKaskadDomain extension = {
        8u, REAPER_KASKAD_DOMAIN_FIELD_GF, 17u, 2u, 0u, 12u
    };
    ReaperKaskadDomain composite = {
        9u, REAPER_KASKAD_DOMAIN_FIELD_GF, 21u, 1u, 0u, 12u
    };
    ReaperKaskadError error;
    uint64_t result = 0u;

    assert(reaper_kaskad_domain_validate(&field, &error));
    assert(reaper_kaskad_domain_add(&field, 20u, 16u, &result, &error));
    assert(result == 2u);
    assert(!reaper_kaskad_domain_validate(&extension, &error));
    assert(error.code == REAPER_KASKAD_ERROR_UNSUPPORTED);
    assert(!reaper_kaskad_domain_validate(&composite, &error));
    assert(error.code == REAPER_KASKAD_ERROR_DOMAIN);
}

static void test_deterministic_dag_order(void) {
    const ReaperKaskadNode nodes[] = {
        {30u, 2u, 0u, 300u, 0u, 0u},
        {10u, 0u, 0u, 100u, 0u, 0u},
        {20u, 1u, 0u, 200u, 0u, 0u}
    };
    const ReaperKaskadEdge edges[] = {
        {20u, 30u, REAPER_KASKAD_EDGE_DATA, 0u, 0u, 0u},
        {10u, 20u, REAPER_KASKAD_EDGE_GUARD, 0u, 0u, 0u}
    };
    const ReaperKaskadGraph graph = {
        NULL, 0u, nodes, 3u, edges, 2u, 4u
    };
    ReaperKaskadError error;

    assert(reaper_kaskad_graph_analyze(&graph, &workspace, &error));
    assert(workspace.component_count == 3u);
    assert(workspace.cyclic_component_count == 0u);
    assert(workspace.execution_count == 3u);
    assert(nodes[workspace.execution_order[0]].node_uid == 10u);
    assert(nodes[workspace.execution_order[1]].node_uid == 20u);
    assert(nodes[workspace.execution_order[2]].node_uid == 30u);
}

static void test_bounded_cycle_and_rejection(void) {
    const ReaperKaskadDomain domain = ring_domain(11u, 17u, 4u);
    const ReaperKaskadNode bounded_nodes[] = {
        {2u, 1u, 11u, 20u, 4u, 17u},
        {1u, 0u, 11u, 10u, 3u, 17u}
    };
    const ReaperKaskadEdge edges[] = {
        {1u, 2u, REAPER_KASKAD_EDGE_DATA, 0u, 0u, 0u},
        {2u, 1u, REAPER_KASKAD_EDGE_INVALIDATE, 0u, 0u, 0u}
    };
    const ReaperKaskadGraph bounded = {
        &domain, 1u, bounded_nodes, 2u, edges, 2u, 1u
    };
    ReaperKaskadError error;
    ReaperKaskadNode unbounded_nodes[2] = {
        {2u, 1u, 11u, 20u, 0u, 17u},
        {1u, 0u, 11u, 10u, 3u, 17u}
    };
    const ReaperKaskadGraph unbounded = {
        &domain, 1u, unbounded_nodes, 2u, edges, 2u, 1u
    };

    assert(reaper_kaskad_graph_analyze(&bounded, &workspace, &error));
    assert(workspace.component_count == 1u);
    assert(workspace.cyclic_component_count == 1u);
    assert(bounded_nodes[workspace.execution_order[0]].node_uid == 1u);
    assert(bounded_nodes[workspace.execution_order[1]].node_uid == 2u);

    assert(!reaper_kaskad_graph_analyze(&unbounded, &workspace, &error));
    assert(error.code == REAPER_KASKAD_ERROR_UNBOUNDED_CYCLE);
}

static void test_invalid_edges_and_nodes_fail_closed(void) {
    const ReaperKaskadNode nodes[] = {
        {1u, 0u, 0u, 0u, 0u, 0u},
        {2u, 1u, 0u, 0u, 0u, 0u}
    };
    const ReaperKaskadEdge missing_endpoint[] = {
        {1u, 99u, REAPER_KASKAD_EDGE_DATA, 0u, 0u, 0u}
    };
    const ReaperKaskadEdge bad_residue[] = {
        {1u, 2u, REAPER_KASKAD_EDGE_MOD_RESIDUE, 7u, 17u, 17u}
    };
    const ReaperKaskadDomain domain = {
        7u, REAPER_KASKAD_DOMAIN_FIELD_GF, 17u, 1u, 0u, 4u
    };
    const ReaperKaskadNode modular_nodes[] = {
        {1u, 0u, 7u, 0u, 0u, 0u},
        {2u, 1u, 7u, 0u, 0u, 0u}
    };
    const ReaperKaskadGraph missing = {
        NULL, 0u, nodes, 2u, missing_endpoint, 1u, 1u
    };
    const ReaperKaskadGraph residue = {
        &domain, 1u, modular_nodes, 2u, bad_residue, 1u, 1u
    };
    ReaperKaskadNode duplicate_nodes[] = {
        {1u, 0u, 0u, 0u, 0u, 0u},
        {1u, 1u, 0u, 0u, 0u, 0u}
    };
    const ReaperKaskadGraph duplicate = {
        NULL, 0u, duplicate_nodes, 2u, NULL, 0u, 1u
    };
    ReaperKaskadError error;

    assert(!reaper_kaskad_graph_analyze(&missing, &workspace, &error));
    assert(error.code == REAPER_KASKAD_ERROR_EDGE_ENDPOINT);
    assert(!reaper_kaskad_graph_analyze(&residue, &workspace, &error));
    assert(error.code == REAPER_KASKAD_ERROR_RESIDUE);
    assert(!reaper_kaskad_graph_analyze(&duplicate, &workspace, &error));
    assert(error.code == REAPER_KASKAD_ERROR_DUPLICATE_NODE);
}

static void test_invalidation_closure_and_epoch(void) {
    const ReaperKaskadNode nodes[] = {
        {30u, 2u, 0u, 30u, 0u, 0u},
        {10u, 0u, 0u, 10u, 0u, 0u},
        {20u, 1u, 0u, 20u, 0u, 0u},
        {40u, 0u, 0u, 40u, 0u, 0u}
    };
    const ReaperKaskadEdge edges[] = {
        {20u, 30u, REAPER_KASKAD_EDGE_INVALIDATE, 0u, 0u, 0u},
        {10u, 40u, REAPER_KASKAD_EDGE_DATA, 0u, 0u, 0u},
        {10u, 20u, REAPER_KASKAD_EDGE_INVALIDATE, 0u, 0u, 0u}
    };
    const ReaperKaskadGraph graph = {
        NULL, 0u, nodes, 4u, edges, 3u, 9u
    };
    uint64_t invalidated[4] = {0u, 0u, 0u, 0u};
    size_t count = 0u;
    ReaperKaskadError error;

    assert(reaper_kaskad_graph_analyze(&graph, &workspace, &error));
    assert(!reaper_kaskad_invalidate(
        &graph, &workspace, 10u, 9u, invalidated, 4u, &count, &error));
    assert(error.code == REAPER_KASKAD_ERROR_EPOCH);

    assert(!reaper_kaskad_invalidate(
        &graph, &workspace, 10u, 10u, invalidated, 2u, &count, &error));
    assert(error.code == REAPER_KASKAD_ERROR_BUFFER);
    assert(count == 3u);

    assert(reaper_kaskad_invalidate(
        &graph, &workspace, 10u, 10u, invalidated, 4u, &count, &error));
    assert(count == 3u);
    assert(invalidated[0] == 10u);
    assert(invalidated[1] == 20u);
    assert(invalidated[2] == 30u);
}

static void test_state_hash_is_stable(void) {
    const ReaperKaskadNode first_nodes[] = {
        {2u, 1u, 0u, 200u, 0u, 0u},
        {1u, 0u, 0u, 100u, 0u, 0u}
    };
    const ReaperKaskadNode reordered_nodes[] = {
        {1u, 0u, 0u, 100u, 0u, 0u},
        {2u, 1u, 0u, 200u, 0u, 0u}
    };
    const ReaperKaskadGraph first = {
        NULL, 0u, first_nodes, 2u, NULL, 0u, 5u
    };
    const ReaperKaskadGraph reordered = {
        NULL, 0u, reordered_nodes, 2u, NULL, 0u, 5u
    };
    ReaperKaskadError error;
    uint64_t first_hash = 0u;
    uint64_t second_hash = 0u;

    assert(reaper_kaskad_graph_analyze(&first, &workspace, &error));
    assert(reaper_kaskad_state_hash(
        &first, &workspace, 12u, &first_hash, &error));
    assert(reaper_kaskad_graph_analyze(&reordered, &workspace, &error));
    assert(reaper_kaskad_state_hash(
        &reordered, &workspace, 12u, &second_hash, &error));
    assert(first_hash == second_hash);
    assert(first_hash != 0u);
}

int main(void) {
    test_modular_domains_and_transfer();
    test_field_descriptor_is_explicit();
    test_deterministic_dag_order();
    test_bounded_cycle_and_rejection();
    test_invalid_edges_and_nodes_fail_closed();
    test_invalidation_closure_and_epoch();
    test_state_hash_is_stable();
    puts("native-kaskad-cascade-v1: ok");
    return 0;
}
