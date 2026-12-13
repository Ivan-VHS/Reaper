#include "reaper/cfg_dominance.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int fail(
    ReaperCfgDominanceError *error,
    ReaperCfgDominanceErrorCode code,
    size_t item_index,
    const char *message
) {
    if (error != NULL) {
        error->code = code;
        error->item_index = item_index;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return 0;
}

static void clear_error(ReaperCfgDominanceError *error) {
    if (error != NULL) {
        error->code = REAPER_CFG_DOMINANCE_ERROR_NONE;
        error->item_index = 0u;
        error->message[0] = '\0';
    }
}

static size_t find_block_index(const ReaperCfgGraph *graph, uint32_t id) {
    for (size_t index = 0u; index < graph->block_count; ++index) {
        if (graph->blocks[index].id == id) return index;
    }
    return SIZE_MAX;
}

static int block_has_successor(
    const ReaperCfgBlock *block,
    uint32_t target_id
) {
    for (size_t index = 0u; index < block->successor_count; ++index) {
        if (block->successors[index] == target_id) return 1;
    }
    return 0;
}

static int validate_graph(
    const ReaperCfgGraph *graph,
    size_t *entry_index,
    ReaperCfgDominanceError *error
) {
    if (graph == NULL || entry_index == NULL || graph->blocks == NULL ||
        graph->block_count == 0u) {
        return fail(error, REAPER_CFG_DOMINANCE_ERROR_ARGUMENT, 0u,
                    "CFG graph and non-empty block array are required");
    }
    if (graph->block_count > REAPER_CFG_DOMINANCE_MAX_BLOCKS) {
        return fail(error, REAPER_CFG_DOMINANCE_ERROR_CAPACITY,
                    graph->block_count, "CFG exceeds the 256-block analysis bound");
    }

    for (size_t index = 0u; index < graph->block_count; ++index) {
        const ReaperCfgBlock *block = &graph->blocks[index];
        if (block->successor_count != 0u && block->successors == NULL) {
            return fail(error, REAPER_CFG_DOMINANCE_ERROR_GRAPH, index,
                        "successor array is missing");
        }
        for (size_t prior = 0u; prior < index; ++prior) {
            if (graph->blocks[prior].id == block->id) {
                return fail(error, REAPER_CFG_DOMINANCE_ERROR_DUPLICATE_BLOCK,
                            index, "block identifiers must be unique");
            }
        }
    }

    *entry_index = find_block_index(graph, graph->entry_block_id);
    if (*entry_index == SIZE_MAX) {
        return fail(error, REAPER_CFG_DOMINANCE_ERROR_ENTRY, 0u,
                    "entry block does not exist");
    }

    for (size_t index = 0u; index < graph->block_count; ++index) {
        const ReaperCfgBlock *block = &graph->blocks[index];
        for (size_t edge = 0u; edge < block->successor_count; ++edge) {
            const uint32_t target_id = block->successors[edge];
            if (find_block_index(graph, target_id) == SIZE_MAX) {
                return fail(error, REAPER_CFG_DOMINANCE_ERROR_SUCCESSOR,
                            index, "CFG edge targets an unknown block");
            }
            for (size_t prior = 0u; prior < edge; ++prior) {
                if (block->successors[prior] == target_id) {
                    return fail(error, REAPER_CFG_DOMINANCE_ERROR_SUCCESSOR,
                                index, "duplicate CFG successor is not canonical");
                }
            }
        }
    }
    return 1;
}

int reaper_cfg_dominators_compute(
    const ReaperCfgGraph *graph,
    ReaperCfgDominanceWorkspace *workspace,
    ReaperCfgDominanceError *error
) {
    size_t entry_index = SIZE_MAX;
    clear_error(error);
    if (workspace != NULL) workspace->verified_graph = NULL;

    if (!validate_graph(graph, &entry_index, error)) return 0;
    if (workspace == NULL) {
        return fail(error, REAPER_CFG_DOMINANCE_ERROR_ARGUMENT, 0u,
                    "dominance workspace is required");
    }

    const size_t count = graph->block_count;
    if (count > REAPER_CFG_DOMINANCE_MAX_BLOCKS) {
        return fail(error, REAPER_CFG_DOMINANCE_ERROR_CAPACITY, count,
                    "CFG exceeds the 256-block analysis bound");
    }
    if (count > SIZE_MAX / count) {
        return fail(error, REAPER_CFG_DOMINANCE_ERROR_CAPACITY, count,
                    "dominance matrix size overflows size_t");
    }
    const size_t matrix_size = count * count;
    if (workspace->reachable == NULL || workspace->dominators == NULL ||
        workspace->scratch == NULL || workspace->stack == NULL ||
        workspace->block_capacity < count ||
        workspace->matrix_capacity < matrix_size ||
        workspace->stack_capacity < count) {
        return fail(error, REAPER_CFG_DOMINANCE_ERROR_CAPACITY, count,
                    "caller workspace does not cover the graph");
    }

    memset(workspace->reachable, 0, count);
    memset(workspace->dominators, 0, matrix_size);
    memset(workspace->scratch, 0, count);

    size_t stack_size = 0u;
    workspace->reachable[entry_index] = 1u;
    workspace->stack[stack_size++] = entry_index;

    while (stack_size != 0u) {
        const size_t current_index = workspace->stack[--stack_size];
        const ReaperCfgBlock *current = &graph->blocks[current_index];
        for (size_t edge = 0u; edge < current->successor_count; ++edge) {
            const size_t target_index =
                find_block_index(graph, current->successors[edge]);
            if (target_index == SIZE_MAX) {
                return fail(error, REAPER_CFG_DOMINANCE_ERROR_SUCCESSOR,
                            current_index, "CFG edge targets an unknown block");
            }
            if (workspace->reachable[target_index] == 0u) {
                workspace->reachable[target_index] = 1u;
                workspace->stack[stack_size++] = target_index;
            }
        }
    }

    for (size_t index = 0u; index < count; ++index) {
        if (workspace->reachable[index] == 0u) {
            return fail(error, REAPER_CFG_DOMINANCE_ERROR_UNREACHABLE,
                        index, "all CFG blocks must be reachable from entry");
        }
    }

    for (size_t row = 0u; row < count; ++row) {
        for (size_t column = 0u; column < count; ++column) {
            workspace->dominators[row * count + column] =
                (uint8_t)(row == entry_index ? row == column : 1u);
        }
    }

    const size_t iteration_limit = matrix_size + 1u;
    int converged = 0;
    for (size_t iteration = 0u; iteration < iteration_limit; ++iteration) {
        int changed = 0;
        for (size_t block_index = 0u; block_index < count; ++block_index) {
            if (block_index == entry_index) continue;

            memset(workspace->scratch, 1, count);
            int has_predecessor = 0;
            const uint32_t block_id = graph->blocks[block_index].id;

            for (size_t predecessor = 0u; predecessor < count; ++predecessor) {
                if (!block_has_successor(&graph->blocks[predecessor], block_id)) {
                    continue;
                }
                has_predecessor = 1;
                for (size_t column = 0u; column < count; ++column) {
                    workspace->scratch[column] = (uint8_t)(
                        workspace->scratch[column] != 0u &&
                        workspace->dominators[predecessor * count + column] != 0u
                    );
                }
            }

            if (!has_predecessor) {
                return fail(error, REAPER_CFG_DOMINANCE_ERROR_PREDECESSOR,
                            block_index, "reachable non-entry block has no predecessor");
            }

            workspace->scratch[block_index] = 1u;
            uint8_t *row = &workspace->dominators[block_index * count];
            for (size_t column = 0u; column < count; ++column) {
                if (row[column] != workspace->scratch[column]) changed = 1;
                row[column] = workspace->scratch[column];
            }
        }

        if (!changed) {
            converged = 1;
            break;
        }
    }

    if (!converged) {
        return fail(error, REAPER_CFG_DOMINANCE_ERROR_CONVERGENCE, count,
                    "dominator analysis exceeded its convergence bound");
    }

    workspace->verified_graph = graph;
    workspace->verified_block_count = count;
    clear_error(error);
    return 1;
}

int reaper_cfg_block_dominates(
    const ReaperCfgGraph *graph,
    const ReaperCfgDominanceWorkspace *workspace,
    uint32_t dominator_block_id,
    uint32_t use_block_id,
    int *dominates_out,
    ReaperCfgDominanceError *error
) {
    clear_error(error);
    if (dominates_out != NULL) *dominates_out = 0;
    if (graph == NULL || workspace == NULL || dominates_out == NULL ||
        workspace->verified_graph != graph ||
        workspace->verified_block_count != graph->block_count ||
        workspace->dominators == NULL) {
        return fail(error, REAPER_CFG_DOMINANCE_ERROR_ARGUMENT, 0u,
                    "dominance query requires the graph's verified workspace");
    }

    const size_t dominator_index = find_block_index(graph, dominator_block_id);
    const size_t use_index = find_block_index(graph, use_block_id);
    if (dominator_index == SIZE_MAX || use_index == SIZE_MAX) {
        return fail(error, REAPER_CFG_DOMINANCE_ERROR_GRAPH, 0u,
                    "dominance query references an unknown block");
    }

    const size_t count = graph->block_count;
    if (count > SIZE_MAX / count || workspace->matrix_capacity < count * count) {
        return fail(error, REAPER_CFG_DOMINANCE_ERROR_CAPACITY, count,
                    "verified dominance matrix is smaller than the graph");
    }

    *dominates_out = workspace->dominators[use_index * count + dominator_index] != 0u;
    clear_error(error);
    return 1;
}
