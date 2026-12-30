#include "reaper/cfg_dominance.h"
#include "reaper/universum_ir_v1.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void prepare_workspace(
    ReaperCfgDominanceWorkspace *workspace,
    uint8_t *reachable,
    uint8_t *dominators,
    uint8_t *scratch,
    size_t *stack,
    size_t block_capacity,
    size_t matrix_capacity,
    size_t stack_capacity
) {
    *workspace = (ReaperCfgDominanceWorkspace){
        reachable, dominators, scratch, stack,
        block_capacity, matrix_capacity, stack_capacity, NULL, 0u
    };
}

static void test_diamond_cfg_dominance(void) {
    static const uint32_t from_entry[] = {1u, 2u};
    static const uint32_t from_left[] = {3u};
    static const uint32_t from_right[] = {3u};
    const ReaperCfgBlock blocks[] = {
        {0u, from_entry, 2u},
        {1u, from_left, 1u},
        {2u, from_right, 1u},
        {3u, NULL, 0u}
    };
    const ReaperCfgGraph graph = {blocks, 4u, 0u};
    uint8_t reachable[4], dominators[16], scratch[4];
    size_t stack[4];
    ReaperCfgDominanceWorkspace workspace;
    ReaperCfgDominanceError error;
    int result = 0;
    uint8_t first_matrix[16];

    prepare_workspace(&workspace, reachable, dominators, scratch, stack, 4u, 16u, 4u);
    assert(reaper_cfg_dominators_compute(&graph, &workspace, &error));
    assert(reaper_cfg_block_dominates(&graph, &workspace, 0u, 3u, &result, &error));
    assert(result == 1);
    assert(reaper_cfg_block_dominates(&graph, &workspace, 1u, 3u, &result, &error));
    assert(result == 0);
    assert(reaper_cfg_block_dominates(&graph, &workspace, 2u, 3u, &result, &error));
    assert(result == 0);
    assert(reaper_cfg_block_dominates(&graph, &workspace, 3u, 3u, &result, &error));
    assert(result == 1);
    memcpy(first_matrix, dominators, sizeof first_matrix);
    assert(reaper_cfg_dominators_compute(&graph, &workspace, &error));
    assert(memcmp(first_matrix, dominators, sizeof first_matrix) == 0);
}

static void test_loop_dominance_converges(void) {
    static const uint32_t from_entry[] = {1u};
    static const uint32_t from_header[] = {2u, 3u};
    static const uint32_t from_body[] = {1u};
    const ReaperCfgBlock blocks[] = {
        {0u, from_entry, 1u},
        {1u, from_header, 2u},
        {2u, from_body, 1u},
        {3u, NULL, 0u}
    };
    const ReaperCfgGraph graph = {blocks, 4u, 0u};
    uint8_t reachable[4], dominators[16], scratch[4];
    size_t stack[4];
    ReaperCfgDominanceWorkspace workspace;
    ReaperCfgDominanceError error;
    int result = 0;

    prepare_workspace(&workspace, reachable, dominators, scratch, stack, 4u, 16u, 4u);
    assert(reaper_cfg_dominators_compute(&graph, &workspace, &error));
    assert(reaper_cfg_block_dominates(&graph, &workspace, 1u, 2u, &result, &error));
    assert(result == 1);
    assert(reaper_cfg_block_dominates(&graph, &workspace, 1u, 3u, &result, &error));
    assert(result == 1);
    assert(reaper_cfg_block_dominates(&graph, &workspace, 2u, 1u, &result, &error));
    assert(result == 0);
}

static void test_unreachable_block_is_rejected(void) {
    static const uint32_t from_entry[] = {1u};
    const ReaperCfgBlock blocks[] = {
        {0u, from_entry, 1u},
        {1u, NULL, 0u},
        {2u, NULL, 0u}
    };
    const ReaperCfgGraph graph = {blocks, 3u, 0u};
    uint8_t reachable[3], dominators[9], scratch[3];
    size_t stack[3];
    ReaperCfgDominanceWorkspace workspace;
    ReaperCfgDominanceError error;

    prepare_workspace(&workspace, reachable, dominators, scratch, stack, 3u, 9u, 3u);
    assert(!reaper_cfg_dominators_compute(&graph, &workspace, &error));
    assert(error.code == REAPER_CFG_DOMINANCE_ERROR_UNREACHABLE);
}

static void test_invalid_graphs_fail_closed(void) {
    static const uint32_t missing_target[] = {9u};
    static const uint32_t from_zero[] = {1u};
    const ReaperCfgBlock missing[] = {{0u, missing_target, 1u}};
    static const uint32_t duplicate_edges[] = {1u, 1u};
    const ReaperCfgBlock duplicates[] = {
        {0u, from_zero, 1u},
        {0u, NULL, 0u}
    };
    const ReaperCfgBlock repeated_successors[] = {
        {0u, duplicate_edges, 2u},
        {1u, NULL, 0u}
    };
    const ReaperCfgBlock valid[] = {{0u, NULL, 0u}};
    const ReaperCfgGraph missing_graph = {missing, 1u, 0u};
    const ReaperCfgGraph duplicate_graph = {duplicates, 2u, 0u};
    const ReaperCfgGraph repeated_successor_graph = {repeated_successors, 2u, 0u};
    const ReaperCfgGraph missing_entry_graph = {valid, 1u, 7u};
    uint8_t reachable[2], dominators[4], scratch[2];
    size_t stack[2];
    ReaperCfgDominanceWorkspace workspace;
    ReaperCfgDominanceError error;

    prepare_workspace(&workspace, reachable, dominators, scratch, stack, 2u, 4u, 2u);
    assert(!reaper_cfg_dominators_compute(&missing_graph, &workspace, &error));
    assert(error.code == REAPER_CFG_DOMINANCE_ERROR_SUCCESSOR);
    assert(!reaper_cfg_dominators_compute(&duplicate_graph, &workspace, &error));
    assert(error.code == REAPER_CFG_DOMINANCE_ERROR_DUPLICATE_BLOCK);
    assert(!reaper_cfg_dominators_compute(&repeated_successor_graph, &workspace, &error));
    assert(error.code == REAPER_CFG_DOMINANCE_ERROR_SUCCESSOR);
    assert(!reaper_cfg_dominators_compute(&missing_entry_graph, &workspace, &error));
    assert(error.code == REAPER_CFG_DOMINANCE_ERROR_ENTRY);
}

static void test_workspace_capacity_is_checked(void) {
    const ReaperCfgBlock blocks[] = {
        {0u, NULL, 0u},
        {1u, NULL, 0u}
    };
    const ReaperCfgGraph graph = {blocks, 2u, 0u};
    uint8_t reachable[2], dominators[3], scratch[2];
    size_t stack[2];
    ReaperCfgDominanceWorkspace workspace;
    ReaperCfgDominanceError error;

    prepare_workspace(&workspace, reachable, dominators, scratch, stack, 2u, 3u, 2u);
    assert(!reaper_cfg_dominators_compute(&graph, &workspace, &error));
    assert(error.code == REAPER_CFG_DOMINANCE_ERROR_CAPACITY);
}

static void test_universum_ir_v1_scalar_cfg(void) {
    static ReaperUv1Type types[] = {
        {1u, REAPER_UV1_I, 8u, 1u},
        {2u, REAPER_UV1_UNIT, 0u, 0u}
    };
    static const ReaperUv1Source sources[] = {{7u, 32u}};
    static const uint32_t entry_points[] = {5u};
    static ReaperUv1Instruction instructions[] = {
        {
            .id = 100u, .opcode = REAPER_UV1_CONST_INT,
            .result = {10u, 1u}, .operand_count = 0u,
            .integer = 127, .span = {7u, 0u, 4u}
        }
    };
    static const ReaperUv1Block blocks[] = {
        {
            .id = 1u, .params = NULL, .param_count = 0u,
            .instructions = instructions, .instruction_count = 1u,
            .term = {
                .kind = REAPER_UV1_RETURN, .value = 10u,
                .edge_count = 0u, .effects = 0u, .span = {7u, 0u, 4u}
            }
        }
    };
    static const ReaperUv1Function functions[] = {
        {5u, 1u, 1u, 0u, blocks, 1u}
    };
    const ReaperUv1Module module = {
        types, 2u, sources, 1u, functions, 1u, entry_points, 1u, 0u
    };
    static ReaperUv1Definition definitions[16];
    static uint32_t instruction_ids[4];
    static uint8_t reachable[256], dominators[256u * 256u], scratch[256];
    static size_t stack[256];
    ReaperUv1Workspace workspace;
    ReaperUv1Error error;

    reaper_universum_ir_v1_workspace_init(
        &workspace, definitions, 16u, instruction_ids, 4u,
        reachable, dominators, scratch, stack,
        256u, 256u * 256u, 256u
    );
    assert(reaper_universum_ir_v1_verify(&module, &workspace, &error));

    instructions[0].integer = 128;
    assert(!reaper_universum_ir_v1_verify(&module, &workspace, &error));
    assert(error.code == REAPER_UV1_OPCODE);

    instructions[0].integer = 127;
    instructions[0].span.end = 33u;
    assert(!reaper_universum_ir_v1_verify(&module, &workspace, &error));
    assert(error.code == REAPER_UV1_EFFECT);
}

int main(void) {
    test_universum_ir_v1_scalar_cfg();
    test_diamond_cfg_dominance();
    test_loop_dominance_converges();
    test_unreachable_block_is_rejected();
    test_invalid_graphs_fail_closed();
    test_workspace_capacity_is_checked();
    puts("native-cfg-dominance: ok");
    return 0;
}
