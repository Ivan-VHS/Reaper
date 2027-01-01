#ifndef REAPER_OPTIMIZER_H
#define REAPER_OPTIMIZER_H

#include "reaper/ir.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_OPTIMIZER_MAX_ITERATIONS 64U

typedef struct {
    size_t iterations;
    size_t folded_nodes;
    int converged;
} ReaperOptimizationReport;

/*
 * Optimize a verified, topologically ordered IR module.
 *
 * The pass set performs checked constant folding for signed i64 unary,
 * arithmetic and bitwise operations plus unsigned u32 arithmetic. Because
 * every operand references an earlier node, one forward pass reaches closure;
 * a budget of one is sufficient. The bounded budget remains in the API for
 * future multi-pass pipelines.
 *
 * A private workspace preserves input/output data when validation or a
 * transformation fails. Output is published only after post-verification.
 * Input and output may alias.
 */
int reaper_ir_optimize_fixed_point(
    const ReaperIrModule *input,
    ReaperIrNode *output,
    size_t output_capacity,
    size_t *output_length,
    size_t max_iterations,
    ReaperOptimizationReport *report,
    ReaperIrError *error
);

/*
 * Fold supported constant i64 unary, arithmetic and bitwise operations,
 * including checked shifts, and checked u32 arithmetic when operands are
 * constants of the matching type.
 * The input module is verified before optimization. Output storage is
 * caller-owned and must hold at least input->length nodes. Input and output
 * may alias. Arithmetic never invokes undefined behavior or silently wraps.
 */
int reaper_ir_fold_constants(
    const ReaperIrModule *input,
    ReaperIrNode *output,
    size_t output_capacity,
    size_t *output_length,
    ReaperIrError *error
);

/*
 * Retain the dependency closure of the terminal RETURN, checked operations
 * that may report runtime errors, and nodes incompatible with the selected
 * RETURN value type's executor. Preserve observable failures and diagnostics.
 * Unsupported/effectful opcodes fail closed. Node order, types and source
 * spans are preserved. Input and output may be the same buffer.
 */
int reaper_ir_implode(
    const ReaperIrModule *input,
    ReaperIrNode *output,
    size_t output_capacity,
    size_t *output_length,
    size_t *removed_nodes,
    ReaperIrError *error
);

/*
 * Run checked fixed-point constant folding, then implosive live-value
 * compaction for one executable module with exactly one terminal RETURN.
 */
int reaper_ir_optimize_executable(
    const ReaperIrModule *input,
    ReaperIrNode *output,
    size_t output_capacity,
    size_t *output_length,
    size_t max_iterations,
    ReaperOptimizationReport *report,
    size_t *removed_nodes,
    ReaperIrError *error
);

#ifdef __cplusplus
}
#endif

#endif
