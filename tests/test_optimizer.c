#include "reaper/optimizer.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define N REAPER_IR_NO_VALUE

static void folds_constant_add(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 19, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 23, 1, 6 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 4 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 2, N, 0, 1, 1 }
    };
    ReaperIrNode out[4];
    size_t length = 0;
    ReaperIrError error;
    ReaperIrModule input = { nodes, 4 };
    assert(reaper_ir_fold_constants(&input, out, 4, &length, &error));
    assert(length == 4);
    assert(out[2].opcode == REAPER_IR_OP_CONST_I64);
    assert(out[2].immediate == 42);
    assert(out[2].lhs == N && out[2].rhs == N);
    assert(out[3].opcode == REAPER_IR_OP_RETURN && out[3].lhs == 2);
}

static void folds_dependency_chain(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 2, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 3, 1, 5 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 7, 1, 9 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 2, 3, 0, 1, 7 }
    };
    ReaperIrNode out[5];
    size_t length = 0;
    ReaperIrError error;
    ReaperIrModule input = { nodes, 5 };
    assert(reaper_ir_fold_constants(&input, out, 5, &length, &error));
    assert(length == 5);
    assert(out[2].opcode == REAPER_IR_OP_CONST_I64 && out[2].immediate == 5);
    assert(out[4].opcode == REAPER_IR_OP_CONST_I64 && out[4].immediate == 12);
}

static void folds_checked_integer_arithmetic(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 100, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 40, 1, 7 },
        { REAPER_IR_OP_SUB_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 5 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 6, 1, 11 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 7, 1, 15 },
        { REAPER_IR_OP_MUL_I64, REAPER_IR_TYPE_I64, 3, 4, 0, 1, 13 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 84, 1, 19 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 2, 1, 24 },
        { REAPER_IR_OP_DIV_I64, REAPER_IR_TYPE_I64, 6, 7, 0, 1, 22 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 2, 5, 0, 1, 27 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 9, 8, 0, 1, 31 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 10, N, 0, 1, 1 }
    };
    ReaperIrNode out[12];
    size_t length = 0;
    ReaperIrError error;
    ReaperIrModule input = { nodes, 12 };
    assert(reaper_ir_fold_constants(&input, out, 12, &length, &error));
    assert(length == 12);
    assert(out[2].opcode == REAPER_IR_OP_CONST_I64 && out[2].immediate == 60);
    assert(out[5].opcode == REAPER_IR_OP_CONST_I64 && out[5].immediate == 42);
    assert(out[8].opcode == REAPER_IR_OP_CONST_I64 && out[8].immediate == 42);
    assert(out[10].opcode == REAPER_IR_OP_CONST_I64 && out[10].immediate == 144);
}

static void folds_bitwise_integer_operations(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 240, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 60, 1, 5 },
        { REAPER_IR_OP_BIT_AND_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 },
        { REAPER_IR_OP_BIT_OR_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 7 },
        { REAPER_IR_OP_BIT_XOR_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 11 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 1, 1, 15 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 7, 1, 19 },
        { REAPER_IR_OP_SHL_I64, REAPER_IR_TYPE_I64, 5, 6, 0, 1, 17 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 3, 1, 23 },
        { REAPER_IR_OP_SHR_I64, REAPER_IR_TYPE_I64, 7, 8, 0, 1, 21 },
        { REAPER_IR_OP_BIT_NOT_I64, REAPER_IR_TYPE_I64, 0, N, 0, 1, 25 }
    };
    ReaperIrNode output[11];
    size_t length = 0U;
    ReaperIrError error;
    ReaperIrModule input = { nodes, 11U };

    assert(reaper_ir_fold_constants(&input, output, 11U, &length, &error));
    assert(length == 11U);
    assert(output[2].opcode == REAPER_IR_OP_CONST_I64 && output[2].immediate == 48);
    assert(output[3].opcode == REAPER_IR_OP_CONST_I64 && output[3].immediate == 252);
    assert(output[4].opcode == REAPER_IR_OP_CONST_I64 && output[4].immediate == 204);
    assert(output[7].opcode == REAPER_IR_OP_CONST_I64 && output[7].immediate == 128);
    assert(output[9].opcode == REAPER_IR_OP_CONST_I64 && output[9].immediate == 16);
    assert(output[10].opcode == REAPER_IR_OP_CONST_I64 && output[10].immediate == -241);
}

static void rejects_invalid_constant_shift_count(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 1, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 64, 1, 5 },
        { REAPER_IR_OP_SHL_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 }
    };
    ReaperIrNode output[3];
    size_t length = 99U;
    ReaperIrError error;
    ReaperIrModule input = { nodes, 3U };

    assert(!reaper_ir_fold_constants(&input, output, 3U, &length, &error));
    assert(length == 0U && error.node_index == 2U);
}

static void folds_floor_division_with_language_sign_rules(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, -7, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 3, 1, 5 },
        { REAPER_IR_OP_DIV_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 7, 1, 9 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, -3, 1, 13 },
        { REAPER_IR_OP_DIV_I64, REAPER_IR_TYPE_I64, 3, 4, 0, 1, 11 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, INT64_MIN, 1, 17 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 3, 1, 27 },
        { REAPER_IR_OP_DIV_I64, REAPER_IR_TYPE_I64, 6, 7, 0, 1, 25 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 8, N, 0, 1, 1 }
    };
    ReaperIrNode output[10];
    size_t length = 0U;
    ReaperIrError error;
    const ReaperIrModule input = { nodes, 10U };

    assert(reaper_ir_fold_constants(&input, output, 10U, &length, &error));
    assert(length == 10U);
    assert(output[2].opcode == REAPER_IR_OP_CONST_I64 && output[2].immediate == -3);
    assert(output[5].opcode == REAPER_IR_OP_CONST_I64 && output[5].immediate == -3);
    assert(output[8].opcode == REAPER_IR_OP_CONST_I64 &&
        output[8].immediate == INT64_C(-3074457345618258603));
}

static void rejects_invalid_constant_arithmetic(void) {
    const ReaperIrNode divide_by_zero[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 1, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 0, 1, 5 },
        { REAPER_IR_OP_DIV_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 }
    };
    const ReaperIrNode multiply_overflow[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, INT64_MAX, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 2, 1, 5 },
        { REAPER_IR_OP_MUL_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 }
    };
    const ReaperIrNode divide_overflow[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, INT64_MIN, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, -1, 1, 5 },
        { REAPER_IR_OP_DIV_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 }
    };
    const ReaperIrNode subtract_overflow[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, INT64_MIN, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 1, 1, 5 },
        { REAPER_IR_OP_SUB_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 }
    };
    const ReaperIrNode *cases[] = {
        divide_by_zero, multiply_overflow, divide_overflow, subtract_overflow
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        ReaperIrNode output[3];
        size_t length = 99;
        ReaperIrError error;
        ReaperIrModule input = { cases[i], 3 };
        assert(!reaper_ir_fold_constants(&input, output, 3, &length, &error));
        assert(length == 0 && error.node_index == 2);
    }
}

static void rejects_multiplication_overflow(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, INT64_MAX, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 2, 1, 5 },
        { REAPER_IR_OP_MUL_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 }
    };
    ReaperIrNode out[3];
    size_t length = 99;
    ReaperIrError error;
    ReaperIrModule input = { nodes, 3 };
    assert(!reaper_ir_fold_constants(&input, out, 3, &length, &error));
    assert(length == 0 && error.node_index == 2);
}

static void rejects_constant_division_by_zero(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 5, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 0, 1, 5 },
        { REAPER_IR_OP_DIV_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 }
    };
    ReaperIrNode out[3];
    size_t length = 99;
    ReaperIrError error;
    ReaperIrModule input = { nodes, 3 };
    assert(!reaper_ir_fold_constants(&input, out, 3, &length, &error));
    assert(length == 0 && error.node_index == 2);
}

static void rejects_signed_overflow(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, INT64_MAX, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 1, 1, 5 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 }
    };
    ReaperIrNode out[3];
    size_t length = 99;
    ReaperIrError error;
    ReaperIrModule input = { nodes, 3 };
    assert(!reaper_ir_fold_constants(&input, out, 3, &length, &error));
    assert(length == 0);
    assert(error.node_index == 2);
}

static void rejects_small_output(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 7, 1, 1 }
    };
    ReaperIrNode out[1];
    size_t length = 0;
    ReaperIrError error;
    ReaperIrModule input = { nodes, 1 };
    assert(!reaper_ir_fold_constants(&input, out, 0, &length, &error));
}

static void supports_in_place_operation(void) {
    ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 10, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 5, 1, 5 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 }
    };
    ReaperIrModule input = { nodes, 3 };
    size_t length = 0;
    ReaperIrError error;
    assert(reaper_ir_fold_constants(&input, nodes, 3, &length, &error));
    assert(length == 3);
    assert(nodes[2].opcode == REAPER_IR_OP_CONST_I64 && nodes[2].immediate == 15);
}

static void fixed_point_pipeline_converges_and_is_idempotent(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 8, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 9, 1, 5 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 2, N, 0, 1, 1 }
    };
    ReaperIrNode optimized[4], optimized_again[4];
    size_t length = 0, length_again = 0;
    ReaperIrError error;
    ReaperOptimizationReport report, second_report;
    ReaperIrModule input = { nodes, 4 };
    assert(reaper_ir_optimize_fixed_point(&input, optimized, 4, &length,
        8, &report, &error));
    assert(length == 4 && report.converged);
    assert(report.iterations == 1);
    assert(report.folded_nodes == 1);
    assert(optimized[2].opcode == REAPER_IR_OP_CONST_I64);
    assert(optimized[2].immediate == 17);

    ReaperIrModule once = { optimized, length };
    assert(reaper_ir_optimize_fixed_point(&once, optimized_again, 4,
        &length_again, 1, &second_report, &error));
    assert(length_again == length);
    assert(second_report.converged && second_report.iterations == 1);
    assert(second_report.folded_nodes == 0);
}

static void fixed_point_pipeline_uses_one_pass_for_dependency_chain(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 2, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 3, 1, 5 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 7, 1, 9 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 2, 3, 0, 1, 7 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 4, N, 0, 1, 1 }
    };
    ReaperIrNode optimized[6];
    size_t length = 0;
    ReaperIrError error;
    ReaperOptimizationReport report;
    ReaperIrModule input = { nodes, 6 };
    assert(reaper_ir_optimize_fixed_point(&input, optimized, 6, &length,
        1, &report, &error));
    assert(length == 6 && report.converged);
    assert(report.iterations == 1 && report.folded_nodes == 2);
    assert(optimized[2].opcode == REAPER_IR_OP_CONST_I64);
    assert(optimized[2].immediate == 5);
    assert(optimized[4].opcode == REAPER_IR_OP_CONST_I64);
    assert(optimized[4].immediate == 12);
}

static void fixed_point_pipeline_keeps_alias_unchanged_on_failure(void) {
    ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, INT64_MAX, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 2, 1, 5 },
        { REAPER_IR_OP_MUL_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 }
    };
    ReaperIrNode original[3];
    memcpy(original, nodes, sizeof nodes);

    ReaperIrModule input = { nodes, 3 };
    size_t length = 77;
    ReaperIrError error;
    ReaperOptimizationReport report;
    assert(!reaper_ir_optimize_fixed_point(&input, nodes, 3, &length,
        1, &report, &error));
    assert(length == 0);
    assert(report.iterations == 1 && !report.converged);
    assert(error.node_index == 2);
    assert(memcmp(nodes, original, sizeof nodes) == 0);
}

static void fixed_point_pipeline_rejects_unbounded_budget(void) {
    ReaperIrNode output[1];
    size_t length = 0;
    ReaperIrError error;
    ReaperOptimizationReport report;
    ReaperIrModule empty = { NULL, 0 };
    assert(!reaper_ir_optimize_fixed_point(&empty, output, 1, &length,
        REAPER_OPTIMIZER_MAX_ITERATIONS + 1U, &report, &error));
}



static void implosion_keeps_only_the_return_dependency_closure(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 19, 1, 1, 0, 2 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 23, 1, 4, 3, 5 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3, 0, 5 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 7, 1, 8, 6, 7 },
        { REAPER_IR_OP_MUL_I64, REAPER_IR_TYPE_I64, 0, 3, 0, 1, 6, 0, 7 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 2, N, 0, 1, 1, 0, 5 }
    };
    const ReaperIrModule input = { nodes, 6, 8 };
    ReaperIrNode compacted[6];
    size_t length = 0U, removed = 0U;
    ReaperIrError error;
    int64_t input_values[6] = {0}, output_values[6] = {0};
    int64_t input_result = 0, output_result = 0;

    assert(reaper_ir_execute_i64(&input, input_values, 6, &input_result, &error));
    assert(reaper_ir_implode(&input, compacted, 6, &length, &removed, &error));
    assert(length == 4U && removed == 2U);
    assert(compacted[0].opcode == REAPER_IR_OP_CONST_I64);
    assert(compacted[1].opcode == REAPER_IR_OP_CONST_I64);
    assert(compacted[2].opcode == REAPER_IR_OP_ADD_I64);
    assert(compacted[2].lhs == 0U && compacted[2].rhs == 1U);
    assert(compacted[3].opcode == REAPER_IR_OP_RETURN && compacted[3].lhs == 2U);
    assert(compacted[0].source_byte_start == 0U &&
           compacted[2].source_byte_end == 5U);

    {
        const ReaperIrModule result = { compacted, length, input.source_bytes };
        assert(reaper_ir_verify(&result, &error));
        assert(reaper_ir_execute_i64(&result, output_values, 6, &output_result, &error));
    }
    assert(input_result == 42 && output_result == input_result);
}

static void implosion_supports_in_place_compaction(void) {
    ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 10, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 5, 1, 4 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 100, 1, 8 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 2, N, 0, 1, 1 }
    };
    const ReaperIrModule input = { nodes, 5 };
    size_t length = 0U, removed = 0U;
    ReaperIrError error;
    int64_t values[5] = {0}, result = 0;

    assert(reaper_ir_implode(&input, nodes, 5, &length, &removed, &error));
    assert(length == 4U && removed == 1U);
    {
        const ReaperIrModule compacted = { nodes, length };
        assert(reaper_ir_execute_i64(&compacted, values, 5, &result, &error));
    }
    assert(result == 15);
}

static void implosion_rejects_non_executable_return_shapes(void) {
    const ReaperIrNode no_return[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 3, 1, 1 }
    };
    const ReaperIrNode non_terminal_return[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 3, 1, 1 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 0, N, 0, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 4, 1, 5 }
    };
    const ReaperIrNode multiple_returns[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 3, 1, 1 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 0, N, 0, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 4, 1, 5 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 2, N, 0, 2, 1 }
    };
    const ReaperIrNode *cases[] = { no_return, non_terminal_return, multiple_returns };
    const size_t lengths[] = { 1U, 3U, 4U };

    for (size_t i = 0U; i < sizeof cases / sizeof cases[0]; ++i) {
        ReaperIrNode output[4];
        size_t output_length = 77U, removed = 88U;
        ReaperIrError error;
        const ReaperIrModule input = { cases[i], lengths[i] };
        assert(!reaper_ir_implode(&input, output, 4, &output_length, &removed, &error));
        assert(output_length == 0U && removed == 0U);
        assert(strstr(error.message, "terminal RETURN") != NULL);
    }
}

static void implosion_rejects_insufficient_output_capacity(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 19, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 23, 1, 4 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 2, N, 0, 1, 1 }
    };
    const ReaperIrModule input = { nodes, 4 };
    ReaperIrNode output[2];
    size_t length = 77U, removed = 88U;
    ReaperIrError error;

    assert(!reaper_ir_implode(&input, output, 2, &length, &removed, &error));
    assert(length == 0U && removed == 0U);
    assert(strstr(error.message, "capacity") != NULL);
}


static void implosion_retains_unused_checked_operations_that_can_trap(void) {
    const ReaperIrNode division_by_zero[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 1, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 0, 1, 3 },
        { REAPER_IR_OP_DIV_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 2 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 42, 1, 6 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 3, N, 0, 1, 1 }
    };
    const ReaperIrNode signed_overflow[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, INT64_MAX, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 1, 1, 3 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 2 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 42, 1, 6 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 3, N, 0, 1, 1 }
    };
    const ReaperIrNode *cases[] = { division_by_zero, signed_overflow };
    const char *expected_errors[] = { "division by zero", "addition overflow" };

    for (size_t i = 0U; i < sizeof cases / sizeof cases[0]; ++i) {
        const ReaperIrModule input = { cases[i], 5U };
        ReaperIrNode compacted[5];
        size_t length = 0U, removed = 0U;
        int64_t input_values[5] = {0}, compacted_values[5] = {0};
        int64_t input_result = -1, compacted_result = -1;
        ReaperIrError input_error, compacted_error;

        assert(!reaper_ir_execute_i64(&input, input_values, 5U,
            &input_result, &input_error));
        assert(strstr(input_error.message, expected_errors[i]) != NULL);

        assert(reaper_ir_implode(&input, compacted, 5U,
            &length, &removed, &compacted_error));
        assert(length == 5U && removed == 0U);

        {
            const ReaperIrModule output = { compacted, length };
            assert(!reaper_ir_execute_i64(&output, compacted_values, 5U,
                &compacted_result, &compacted_error));
        }
        assert(strstr(compacted_error.message, expected_errors[i]) != NULL);
    }
}


static void implosion_retains_executor_incompatible_nodes_as_diagnostic_roots(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 42, 1, 1 },
        { REAPER_IR_OP_CONST_U32, REAPER_IR_TYPE_U32, N, N, 7, 1, 4 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 0, N, 0, 1, 1 }
    };
    const ReaperIrModule input = { nodes, 3U };
    ReaperIrNode compacted[3];
    size_t length = 0U, removed = 0U;
    int64_t input_values[3] = {0}, output_values[3] = {0};
    int64_t input_result = 0, output_result = 0;
    ReaperIrError input_error, output_error;

    assert(reaper_ir_verify(&input, &input_error));
    assert(!reaper_ir_execute_i64(&input, input_values, 3U,
        &input_result, &input_error));
    assert(input_error.node_index == 1U);
    assert(strstr(input_error.message, "unsupported executable IR opcode") != NULL);

    assert(reaper_ir_implode(&input, compacted, 3U,
        &length, &removed, &output_error));
    assert(length == 3U && removed == 0U);

    {
        const ReaperIrModule output = { compacted, length };
        assert(reaper_ir_verify(&output, &output_error));
        assert(!reaper_ir_execute_i64(&output, output_values, 3U,
            &output_result, &output_error));
    }
    assert(output_error.node_index == input_error.node_index);
    assert(strcmp(output_error.message, input_error.message) == 0);
}

static void executable_optimization_folds_then_implodes(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 8, 1, 1 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 9, 1, 5 },
        { REAPER_IR_OP_ADD_I64, REAPER_IR_TYPE_I64, 0, 1, 0, 1, 3 },
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 55, 1, 9 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 2, N, 0, 1, 1 }
    };
    const ReaperIrModule input = { nodes, 5 };
    ReaperIrNode output[5];
    size_t length = 0U, removed = 0U;
    ReaperOptimizationReport report;
    ReaperIrError error;
    int64_t values[5] = {0}, result = 0;

    assert(reaper_ir_optimize_executable(&input, output, 5, &length,
        8U, &report, &removed, &error));
    assert(report.converged && report.folded_nodes == 1U);
    assert(length == 2U && removed == 3U);
    assert(output[0].opcode == REAPER_IR_OP_CONST_I64 && output[0].immediate == 17);
    assert(output[1].opcode == REAPER_IR_OP_RETURN && output[1].lhs == 0U);
    {
        const ReaperIrModule optimized = { output, length };
        assert(reaper_ir_execute_i64(&optimized, values, 5, &result, &error));
    }
    assert(result == 17);
}

static void folds_checked_i64_negation(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, 7, 1, 1 },
        { REAPER_IR_OP_NEG_I64, REAPER_IR_TYPE_I64, 0, N, 0, 1, 3 }
    };
    ReaperIrNode output[2];
    size_t length = 0U;
    ReaperIrError error;
    const ReaperIrModule input = { nodes, 2U };

    assert(reaper_ir_fold_constants(&input, output, 2U, &length, &error));
    assert(length == 2U);
    assert(output[1].opcode == REAPER_IR_OP_CONST_I64);
    assert(output[1].immediate == -7);
    assert(output[1].lhs == N && output[1].rhs == N);
}

static void rejects_i64_negation_overflow(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_I64, REAPER_IR_TYPE_I64, N, N, INT64_MIN, 1, 1 },
        { REAPER_IR_OP_NEG_I64, REAPER_IR_TYPE_I64, 0, N, 0, 1, 3 }
    };
    ReaperIrNode output[2];
    size_t length = 99U;
    ReaperIrError error;
    const ReaperIrModule input = { nodes, 2U };

    assert(!reaper_ir_fold_constants(&input, output, 2U, &length, &error));
    assert(length == 0U && error.node_index == 1U);
    assert(strstr(error.message, "negation overflows") != NULL);
}

static void folds_checked_u32_arithmetic_and_preserves_execution(void) {
    const ReaperIrNode nodes[] = {
        { REAPER_IR_OP_CONST_U32, REAPER_IR_TYPE_U32, N, N, 42, 1, 1 },
        { REAPER_IR_OP_CONST_U32, REAPER_IR_TYPE_U32, N, N, 7, 1, 5 },
        { REAPER_IR_OP_ADD_U32, REAPER_IR_TYPE_U32, 0, 1, 0, 1, 3 },
        { REAPER_IR_OP_SUB_U32, REAPER_IR_TYPE_U32, 2, 1, 0, 1, 7 },
        { REAPER_IR_OP_CONST_U32, REAPER_IR_TYPE_U32, N, N, 6, 1, 11 },
        { REAPER_IR_OP_MUL_U32, REAPER_IR_TYPE_U32, 3, 4, 0, 1, 9 },
        { REAPER_IR_OP_DIV_U32, REAPER_IR_TYPE_U32, 5, 4, 0, 1, 13 },
        { REAPER_IR_OP_RETURN, REAPER_IR_TYPE_UNIT, 6, N, 0, 1, 1 }
    };
    const ReaperIrModule input = { nodes, 8U };
    ReaperIrNode optimized[8];
    uint32_t before_values[8] = {0U}, after_values[8] = {0U};
    uint32_t before_result = 0U, after_result = 0U;
    size_t length = 0U, removed = 0U;
    ReaperOptimizationReport report;
    ReaperIrError error;

    assert(reaper_ir_execute_u32(&input, before_values, 8U, &before_result, &error));
    assert(before_result == 42U);
    assert(reaper_ir_optimize_executable(&input, optimized, 8U, &length,
        8U, &report, &removed, &error));
    assert(report.converged && report.folded_nodes == 4U);
    assert(length == 2U && removed == 6U);
    assert(optimized[0].opcode == REAPER_IR_OP_CONST_U32);
    assert(optimized[0].immediate == 42);
    assert(optimized[1].opcode == REAPER_IR_OP_RETURN && optimized[1].lhs == 0U);

    {
        const ReaperIrModule result = { optimized, length };
        assert(reaper_ir_execute_u32(&result, after_values, 8U, &after_result, &error));
    }
    assert(after_result == before_result);
}

static void rejects_invalid_constant_u32_arithmetic(void) {
    const ReaperIrNode add_overflow[] = {
        { REAPER_IR_OP_CONST_U32, REAPER_IR_TYPE_U32, N, N, UINT32_MAX, 1, 1 },
        { REAPER_IR_OP_CONST_U32, REAPER_IR_TYPE_U32, N, N, 1, 1, 5 },
        { REAPER_IR_OP_ADD_U32, REAPER_IR_TYPE_U32, 0, 1, 0, 1, 3 }
    };
    const ReaperIrNode sub_underflow[] = {
        { REAPER_IR_OP_CONST_U32, REAPER_IR_TYPE_U32, N, N, 0, 1, 1 },
        { REAPER_IR_OP_CONST_U32, REAPER_IR_TYPE_U32, N, N, 1, 1, 5 },
        { REAPER_IR_OP_SUB_U32, REAPER_IR_TYPE_U32, 0, 1, 0, 1, 3 }
    };
    const ReaperIrNode mul_overflow[] = {
        { REAPER_IR_OP_CONST_U32, REAPER_IR_TYPE_U32, N, N, UINT32_MAX, 1, 1 },
        { REAPER_IR_OP_CONST_U32, REAPER_IR_TYPE_U32, N, N, 2, 1, 5 },
        { REAPER_IR_OP_MUL_U32, REAPER_IR_TYPE_U32, 0, 1, 0, 1, 3 }
    };
    const ReaperIrNode div_zero[] = {
        { REAPER_IR_OP_CONST_U32, REAPER_IR_TYPE_U32, N, N, 42, 1, 1 },
        { REAPER_IR_OP_CONST_U32, REAPER_IR_TYPE_U32, N, N, 0, 1, 5 },
        { REAPER_IR_OP_DIV_U32, REAPER_IR_TYPE_U32, 0, 1, 0, 1, 3 }
    };
    const ReaperIrNode *cases[] = { add_overflow, sub_underflow, mul_overflow, div_zero };

    for (size_t i = 0U; i < sizeof cases / sizeof cases[0]; ++i) {
        const ReaperIrModule input = { cases[i], 3U };
        ReaperIrNode output[3];
        size_t length = 99U;
        ReaperIrError error;

        assert(!reaper_ir_fold_constants(&input, output, 3U, &length, &error));
        assert(length == 0U && error.node_index == 2U);
    }
}

int main(void) {
    folds_constant_add();
    folds_checked_integer_arithmetic();
    folds_checked_arithmetic_chain();
    rejects_invalid_constant_arithmetic();
    folds_dependency_chain();
    folds_bitwise_integer_operations();
    rejects_invalid_constant_shift_count();
    folds_checked_arithmetic_chain();
    rejects_multiplication_overflow();
    rejects_constant_division_by_zero();
    rejects_signed_overflow();
    rejects_small_output();
    supports_in_place_operation();
    fixed_point_pipeline_converges_and_is_idempotent();
    fixed_point_pipeline_uses_one_pass_for_dependency_chain();
    fixed_point_pipeline_keeps_alias_unchanged_on_failure();
    fixed_point_pipeline_rejects_unbounded_budget();
    folds_checked_i64_negation();
    folds_floor_division_with_language_sign_rules();
    rejects_i64_negation_overflow();
    folds_checked_u32_arithmetic_and_preserves_execution();
    rejects_invalid_constant_u32_arithmetic();
    puts("native optimizer tests passed");
    return 0;
}
