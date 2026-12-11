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
 * The current pass set performs checked constant folding. Because every
 * operand references an earlier node, one forward pass reaches closure for
 * this pass set; a budget of one is sufficient. The bounded budget remains
 * in the API for compatibility with future multi-pass pipelines.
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
 * including checked shifts, when their operands are CONST_I64.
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

#ifdef __cplusplus
}
#endif

#endif
