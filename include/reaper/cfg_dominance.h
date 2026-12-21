#ifndef REAPER_CFG_DOMINANCE_H
#define REAPER_CFG_DOMINANCE_H

#define REAPER_CFG_DOMINANCE_MAX_BLOCKS 256u

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    REAPER_CFG_DOMINANCE_ERROR_NONE = 0,
    REAPER_CFG_DOMINANCE_ERROR_ARGUMENT,
    REAPER_CFG_DOMINANCE_ERROR_GRAPH,
    REAPER_CFG_DOMINANCE_ERROR_DUPLICATE_BLOCK,
    REAPER_CFG_DOMINANCE_ERROR_SUCCESSOR,
    REAPER_CFG_DOMINANCE_ERROR_ENTRY,
    REAPER_CFG_DOMINANCE_ERROR_UNREACHABLE,
    REAPER_CFG_DOMINANCE_ERROR_CAPACITY,
    REAPER_CFG_DOMINANCE_ERROR_PREDECESSOR,
    REAPER_CFG_DOMINANCE_ERROR_CONVERGENCE
} ReaperCfgDominanceErrorCode;

typedef struct {
    uint32_t id;
    const uint32_t *successors;
    size_t successor_count;
} ReaperCfgBlock;

typedef struct {
    const ReaperCfgBlock *blocks;
    size_t block_count;
    uint32_t entry_block_id;
} ReaperCfgGraph;

typedef struct {
    uint8_t *reachable;
    uint8_t *dominators;
    uint8_t *scratch;
    size_t *stack;
    size_t block_capacity;
    size_t matrix_capacity;
    size_t stack_capacity;
    const ReaperCfgGraph *verified_graph;
    size_t verified_block_count;
} ReaperCfgDominanceWorkspace;

typedef struct {
    ReaperCfgDominanceErrorCode code;
    size_t item_index;
    char message[160];
} ReaperCfgDominanceError;

/*
 * Compute a complete dominator matrix for a reachable CFG.
 *
 * The caller owns every workspace buffer. reachable and scratch each need
 * block_count bytes, stack needs block_count size_t entries, and dominators
 * needs block_count squared bytes. matrix_capacity is measured in bytes.
 * Row "use" contains the blocks that dominate that use block. No allocation
 * or global state is used.
 *
 * The graph must remain immutable until all reaper_cfg_block_dominates()
 * queries using the resulting workspace have completed.
 *
 * Returns 1 on success and 0 on malformed input, unreachable blocks,
 * insufficient workspace or a failed convergence bound.
 */
int reaper_cfg_dominators_compute(
    const ReaperCfgGraph *graph,
    ReaperCfgDominanceWorkspace *workspace,
    ReaperCfgDominanceError *error
);

/*
 * Query whether dominator_block_id dominates use_block_id.
 * Returns 1 when the query completed, 0 for an invalid query/workspace.
 * The boolean answer is written to dominates_out.
 */
int reaper_cfg_block_dominates(
    const ReaperCfgGraph *graph,
    const ReaperCfgDominanceWorkspace *workspace,
    uint32_t dominator_block_id,
    uint32_t use_block_id,
    int *dominates_out,
    ReaperCfgDominanceError *error
);

#ifdef __cplusplus
}
#endif

#endif
