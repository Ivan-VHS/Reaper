#include "reaper/optimizer.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail(ReaperIrError *error, size_t index, const char *message) {
    if (error != NULL) {
        error->node_index = index;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return 0;
}

static int add_overflows_i64(int64_t a, int64_t b) {
    if (b > 0) return a > INT64_MAX - b;
    if (b < 0) return a < INT64_MIN - b;
    return 0;
}

static int sub_overflows_i64(int64_t a, int64_t b) {
    if (b < 0) return a > INT64_MAX + b;
    if (b > 0) return a < INT64_MIN + b;
    return 0;
}

static int mul_overflows_i64(int64_t a, int64_t b) {
    if (a == 0 || b == 0) return 0;
    if (a == -1) return b == INT64_MIN;
    if (b == -1) return a == INT64_MIN;
    if (a > 0) {
        if (b > 0) return a > INT64_MAX / b;
        return b < INT64_MIN / a;
    }
    if (b > 0) return a < INT64_MIN / b;
    return a < INT64_MAX / b;
}

static int same_node(const ReaperIrNode *a, const ReaperIrNode *b) {
    return a->opcode == b->opcode && a->type == b->type &&
        a->lhs == b->lhs && a->rhs == b->rhs &&
        a->immediate == b->immediate &&
        a->source_line == b->source_line &&
        a->source_column == b->source_column &&
        a->source_byte_start == b->source_byte_start &&
        a->source_byte_end == b->source_byte_end;
}

/*
 * The caller verifies the module before entering this pass. Reaper IR is
 * topologically ordered, so every operand has already been rewritten when
 * its consumer is reached. The current pass set therefore reaches closure
 * in one forward traversal.
 */
static int fold_constants_verified(
    const ReaperIrModule *input,
    ReaperIrNode *output,
    size_t *folded_nodes,
    ReaperIrError *error
) {
    size_t changed = 0U;

    for (size_t i = 0U; i < input->length; ++i) {
        const ReaperIrNode original = input->nodes[i];
        ReaperIrNode node = original;

        if (node.opcode == REAPER_IR_OP_NEG_I64) {
            const ReaperIrNode *operand = &output[node.lhs];
            if (operand->opcode == REAPER_IR_OP_CONST_I64) {
                if (operand->immediate == INT64_MIN)
                    return fail(error, i, "constant negation overflows signed i64");
                node.opcode = REAPER_IR_OP_CONST_I64;
                node.lhs = REAPER_IR_NO_VALUE;
                node.rhs = REAPER_IR_NO_VALUE;
                node.immediate = -operand->immediate;
            }
        }

        if (node.opcode == REAPER_IR_OP_BIT_NOT_I64) {
            const ReaperIrNode *operand = &output[node.lhs];
            if (operand->opcode == REAPER_IR_OP_CONST_I64) {
                uint64_t bits = 0U;
                int64_t value = 0;
                memcpy(&bits, &operand->immediate, sizeof bits);
                bits = ~bits;
                memcpy(&value, &bits, sizeof value);
                node.opcode = REAPER_IR_OP_CONST_I64;
                node.lhs = REAPER_IR_NO_VALUE;
                node.rhs = REAPER_IR_NO_VALUE;
                node.immediate = value;
            }
        }

        if (node.opcode == REAPER_IR_OP_ADD_I64 ||
            node.opcode == REAPER_IR_OP_SUB_I64 ||
            node.opcode == REAPER_IR_OP_MUL_I64 ||
            node.opcode == REAPER_IR_OP_DIV_I64 ||
            node.opcode == REAPER_IR_OP_BIT_AND_I64 ||
            node.opcode == REAPER_IR_OP_BIT_OR_I64 ||
            node.opcode == REAPER_IR_OP_BIT_XOR_I64 ||
            node.opcode == REAPER_IR_OP_SHL_I64 ||
            node.opcode == REAPER_IR_OP_SHR_I64) {
            const ReaperIrNode *lhs = &output[node.lhs];
            const ReaperIrNode *rhs = &output[node.rhs];

            if (lhs->opcode == REAPER_IR_OP_CONST_I64 &&
                rhs->opcode == REAPER_IR_OP_CONST_I64) {
                int64_t value = 0;

                switch (node.opcode) {
                case REAPER_IR_OP_ADD_I64:
                    if (add_overflows_i64(lhs->immediate, rhs->immediate))
                        return fail(error, i, "constant addition overflows signed i64");
                    value = lhs->immediate + rhs->immediate;
                    break;
                case REAPER_IR_OP_SUB_I64:
                    if (sub_overflows_i64(lhs->immediate, rhs->immediate))
                        return fail(error, i, "constant subtraction overflows signed i64");
                    value = lhs->immediate - rhs->immediate;
                    break;
                case REAPER_IR_OP_MUL_I64:
                    if (mul_overflows_i64(lhs->immediate, rhs->immediate))
                        return fail(error, i, "constant multiplication overflows signed i64");
                    value = lhs->immediate * rhs->immediate;
                    break;
                case REAPER_IR_OP_DIV_I64:
                    if (rhs->immediate == 0)
                        return fail(error, i, "constant division by zero");
                    if (lhs->immediate == INT64_MIN && rhs->immediate == -1)
                        return fail(error, i, "constant division overflows signed i64");
                    if (!reaper_ir_floor_div_i64_checked(lhs->immediate,
                            rhs->immediate, &value))
                        return fail(error, i, "constant signed i64 floor division failed");
                    break;
                case REAPER_IR_OP_BIT_AND_I64:
                case REAPER_IR_OP_BIT_OR_I64:
                case REAPER_IR_OP_BIT_XOR_I64:
                case REAPER_IR_OP_SHL_I64:
                case REAPER_IR_OP_SHR_I64: {
                    uint64_t left = 0U;
                    uint64_t right = 0U;
                    uint64_t bits = 0U;
                    memcpy(&left, &lhs->immediate, sizeof left);
                    memcpy(&right, &rhs->immediate, sizeof right);

                    if ((node.opcode == REAPER_IR_OP_SHL_I64 ||
                         node.opcode == REAPER_IR_OP_SHR_I64) &&
                        (rhs->immediate < 0 || rhs->immediate >= 64)) {
                        return fail(error, i,
                            "constant bit shift count must be between 0 and 63");
                    }
                    if (node.opcode == REAPER_IR_OP_BIT_AND_I64) bits = left & right;
                    else if (node.opcode == REAPER_IR_OP_BIT_OR_I64) bits = left | right;
                    else if (node.opcode == REAPER_IR_OP_BIT_XOR_I64) bits = left ^ right;
                    else if (node.opcode == REAPER_IR_OP_SHL_I64)
                        bits = left << (unsigned)rhs->immediate;
                    else bits = left >> (unsigned)rhs->immediate;
                    memcpy(&value, &bits, sizeof value);
                    break;
                }
                default:
                    return fail(error, i, "unsupported integer arithmetic opcode");
                }

                node.opcode = REAPER_IR_OP_CONST_I64;
                node.lhs = REAPER_IR_NO_VALUE;
                node.rhs = REAPER_IR_NO_VALUE;
                node.immediate = value;
            }
        }

        if (node.opcode == REAPER_IR_OP_ADD_U32 ||
            node.opcode == REAPER_IR_OP_SUB_U32 ||
            node.opcode == REAPER_IR_OP_MUL_U32 ||
            node.opcode == REAPER_IR_OP_DIV_U32) {
            const ReaperIrNode *lhs = &output[node.lhs];
            const ReaperIrNode *rhs = &output[node.rhs];

            if (lhs->opcode == REAPER_IR_OP_CONST_U32 &&
                rhs->opcode == REAPER_IR_OP_CONST_U32) {
                const uint32_t left = (uint32_t)lhs->immediate;
                const uint32_t right = (uint32_t)rhs->immediate;
                uint32_t value = 0U;

                switch (node.opcode) {
                case REAPER_IR_OP_ADD_U32:
                    if (left > UINT32_MAX - right)
                        return fail(error, i, "constant addition overflows unsigned u32");
                    value = left + right;
                    break;
                case REAPER_IR_OP_SUB_U32:
                    if (left < right)
                        return fail(error, i, "constant subtraction underflows unsigned u32");
                    value = left - right;
                    break;
                case REAPER_IR_OP_MUL_U32:
                    if (right != 0U && left > UINT32_MAX / right)
                        return fail(error, i, "constant multiplication overflows unsigned u32");
                    value = left * right;
                    break;
                case REAPER_IR_OP_DIV_U32:
                    if (right == 0U)
                        return fail(error, i, "constant unsigned division by zero");
                    value = left / right;
                    break;
                default:
                    return fail(error, i, "unsupported unsigned arithmetic opcode");
                }

                node.opcode = REAPER_IR_OP_CONST_U32;
                node.lhs = REAPER_IR_NO_VALUE;
                node.rhs = REAPER_IR_NO_VALUE;
                node.immediate = (int64_t)value;
            }
        }

        output[i] = node;
        if (!same_node(&original, &node)) ++changed;
    }

    if (folded_nodes != NULL) *folded_nodes = changed;
    return 1;
}

int reaper_ir_fold_constants(
    const ReaperIrModule *input,
    ReaperIrNode *output,
    size_t output_capacity,
    size_t *output_length,
    ReaperIrError *error
) {
    if (output_length != NULL) *output_length = 0U;
    if (error != NULL) {
        error->node_index = 0U;
        error->message[0] = '\0';
    }
    if (input == NULL || output_length == NULL ||
        (input->length != 0U && (input->nodes == NULL || output == NULL))) {
        return fail(error, 0U, "input, output storage, and output length are required");
    }
    if (output_capacity < input->length) {
        return fail(error, 0U, "output capacity is smaller than input module");
    }
    if (!reaper_ir_verify(input, error)) return 0;
    if (!fold_constants_verified(input, output, NULL, error)) return 0;

    ReaperIrModule folded = { output, input->length, input->source_bytes };
    if (!reaper_ir_verify(&folded, error)) return 0;
    *output_length = input->length;
    return 1;
}

int reaper_ir_optimize_fixed_point(
    const ReaperIrModule *input,
    ReaperIrNode *output,
    size_t output_capacity,
    size_t *output_length,
    size_t max_iterations,
    ReaperOptimizationReport *report,
    ReaperIrError *error
) {
    if (output_length != NULL) *output_length = 0U;
    if (error != NULL) {
        error->node_index = 0U;
        error->message[0] = '\0';
    }
    if (report != NULL) {
        report->iterations = 0U;
        report->folded_nodes = 0U;
        report->converged = 0;
    }
    if (input == NULL || output_length == NULL || report == NULL ||
        (input->length != 0U && (input->nodes == NULL || output == NULL))) {
        return fail(error, 0U, "input, output, length and report are required");
    }
    if (max_iterations == 0U || max_iterations > REAPER_OPTIMIZER_MAX_ITERATIONS) {
        return fail(error, 0U, "optimizer pass budget must be between 1 and 64");
    }
    if (output_capacity < input->length) {
        return fail(error, 0U, "output capacity is smaller than input module");
    }
    if (!reaper_ir_verify(input, error)) return 0;
    if (input->length > SIZE_MAX / sizeof(ReaperIrNode)) {
        return fail(error, 0U, "IR module size exceeds optimizer workspace limits");
    }
    if (input->length == 0U) {
        report->iterations = 1U;
        report->converged = 1;
        return 1;
    }

    const size_t workspace_bytes = input->length * sizeof(ReaperIrNode);
    ReaperIrNode *working = malloc(workspace_bytes);
    if (working == NULL) {
        return fail(error, 0U, "unable to allocate bounded optimizer workspace");
    }

    memcpy(working, input->nodes, workspace_bytes);
    ReaperIrModule working_module = {
        working, input->length, input->source_bytes
    };
    size_t folded_nodes = 0U;
    int success = 0;

    /* A verified topological IR needs only one pass for the current pass set. */
    report->iterations = 1U;
    if (!fold_constants_verified(&working_module, working, &folded_nodes, error))
        goto cleanup;

    ReaperIrModule optimized = {
        working, input->length, input->source_bytes
    };
    if (!reaper_ir_verify(&optimized, error)) goto cleanup;

    /* Publish only after the complete pass and its post-verifier succeed. */
    memmove(output, working, workspace_bytes);
    *output_length = input->length;
    report->folded_nodes = folded_nodes;
    report->converged = 1;
    success = 1;

cleanup:
    free(working);
    return success;
}


static int mark_live_reference(
    unsigned char *live,
    size_t current_index,
    uint32_t reference,
    size_t node_index,
    ReaperIrError *error
) {
    if (reference == REAPER_IR_NO_VALUE || (size_t)reference >= current_index) {
        return fail(error, node_index, "implosion encountered an invalid dependency reference");
    }
    live[reference] = 1U;
    return 1;
}

static int compact_reference(
    uint32_t original_reference,
    const size_t *remap,
    uint32_t *compacted_reference,
    size_t node_index,
    ReaperIrError *error
) {
    size_t mapped = remap[original_reference];
    if (mapped == SIZE_MAX || mapped >= (size_t)REAPER_IR_NO_VALUE) {
        return fail(error, node_index, "implosion could not resolve a live dependency");
    }
    *compacted_reference = (uint32_t)mapped;
    return 1;
}

/*
 * The executor reports checked arithmetic failures even when their results
 * are unused. Keep such operations as observable roots until a proof pass can
 * establish that they cannot fail for the actual operands.
 */
static int opcode_may_trap(ReaperIrOpcode opcode) {
    switch (opcode) {
    case REAPER_IR_OP_NEG_I64:
    case REAPER_IR_OP_ADD_I64:
    case REAPER_IR_OP_SUB_I64:
    case REAPER_IR_OP_MUL_I64:
    case REAPER_IR_OP_DIV_I64:
    case REAPER_IR_OP_ADD_U32:
    case REAPER_IR_OP_SUB_U32:
    case REAPER_IR_OP_MUL_U32:
    case REAPER_IR_OP_DIV_U32:
    case REAPER_IR_OP_SHL_I64:
    case REAPER_IR_OP_SHR_I64:
        return 1;
    default:
        return 0;
    }
}

int reaper_ir_implode(
    const ReaperIrModule *input,
    ReaperIrNode *output,
    size_t output_capacity,
    size_t *output_length,
    size_t *removed_nodes,
    ReaperIrError *error
) {
    if (output_length != NULL) *output_length = 0U;
    if (removed_nodes != NULL) *removed_nodes = 0U;
    if (error != NULL) {
        error->node_index = 0U;
        error->message[0] = '\\0';
    }
    if (input == NULL || output_length == NULL || removed_nodes == NULL ||
        (input->length != 0U && (input->nodes == NULL || output == NULL))) {
        return fail(error, 0U, "input, output storage, length and removal count are required");
    }
    if (!reaper_ir_verify(input, error)) return 0;
    if (input->length == 0U) {
        return fail(error, 0U, "executable IR must contain exactly one terminal RETURN");
    }
    if (input->length > SIZE_MAX / sizeof(size_t) ||
        input->length > SIZE_MAX / sizeof(ReaperIrNode)) {
        return fail(error, 0U, "IR module exceeds implosion workspace limits");
    }

    size_t return_count = 0U;
    size_t return_index = 0U;
    for (size_t i = 0U; i < input->length; ++i) {
        if (input->nodes[i].opcode == REAPER_IR_OP_RETURN) {
            ++return_count;
            return_index = i;
        }
    }
    if (return_count != 1U || return_index != input->length - 1U) {
        return fail(error, return_index,
            "implosion requires exactly one terminal RETURN");
    }

    const ReaperIrType executable_type =
        input->nodes[input->nodes[return_index].lhs].type;

    unsigned char *live = calloc(input->length, sizeof *live);
    size_t *remap = malloc(input->length * sizeof *remap);
    ReaperIrNode *compacted = malloc(input->length * sizeof *compacted);
    if (live == NULL || remap == NULL || compacted == NULL) {
        free(live);
        free(remap);
        free(compacted);
        return fail(error, 0U, "unable to allocate bounded implosion workspace");
    }

    for (size_t i = 0U; i < input->length; ++i) remap[i] = SIZE_MAX;
    live[return_index] = 1U;

    /*
     * IR references always point backwards, so one reverse pass computes the
     * complete transitive dependency closure without recursion or a work queue.
     */
    for (size_t cursor = input->length; cursor > 0U; --cursor) {
        size_t i = cursor - 1U;
        const ReaperIrNode *node = &input->nodes[i];
        /*
         * Preserve checked failures and nodes that the executor selected by
         * RETURN's value type cannot execute. Both are observable diagnostics.
         */
        if (live[i] == 0U &&
            (opcode_may_trap(node->opcode) || node->type != executable_type)) {
            live[i] = 1U;
        }
        if (live[i] == 0U) continue;

        switch (node->opcode) {
        case REAPER_IR_OP_CONST_I64:
        case REAPER_IR_OP_CONST_U32:
            break;
        case REAPER_IR_OP_NEG_I64:
        case REAPER_IR_OP_BIT_NOT_I64:
        case REAPER_IR_OP_RETURN:
            if (!mark_live_reference(live, i, node->lhs, i, error)) goto cleanup;
            break;
        case REAPER_IR_OP_ADD_I64:
        case REAPER_IR_OP_SUB_I64:
        case REAPER_IR_OP_MUL_I64:
        case REAPER_IR_OP_DIV_I64:
        case REAPER_IR_OP_ADD_U32:
        case REAPER_IR_OP_SUB_U32:
        case REAPER_IR_OP_MUL_U32:
        case REAPER_IR_OP_DIV_U32:
        case REAPER_IR_OP_BIT_AND_I64:
        case REAPER_IR_OP_BIT_OR_I64:
        case REAPER_IR_OP_BIT_XOR_I64:
        case REAPER_IR_OP_SHL_I64:
        case REAPER_IR_OP_SHR_I64:
            if (!mark_live_reference(live, i, node->lhs, i, error) ||
                !mark_live_reference(live, i, node->rhs, i, error)) {
                goto cleanup;
            }
            break;
        default:
            (void)fail(error, i,
                "implosion refuses an opcode without an explicit purity rule");
            goto cleanup;
        }
    }

    size_t retained_count = 0U;
    for (size_t i = 0U; i < input->length; ++i) {
        if (live[i] != 0U) ++retained_count;
    }
    if (output_capacity < retained_count) {
        (void)fail(error, return_index,
            "output capacity is smaller than the live dependency closure");
        goto cleanup;
    }

    size_t write_index = 0U;
    for (size_t i = 0U; i < input->length; ++i) {
        if (live[i] == 0U) continue;
        if (write_index >= (size_t)REAPER_IR_NO_VALUE) {
            (void)fail(error, i, "compacted IR exceeds the value-reference range");
            goto cleanup;
        }

        ReaperIrNode node = input->nodes[i];
        switch (node.opcode) {
        case REAPER_IR_OP_NEG_I64:
        case REAPER_IR_OP_BIT_NOT_I64:
        case REAPER_IR_OP_RETURN:
            if (!compact_reference(node.lhs, remap, &node.lhs, i, error))
                goto cleanup;
            break;
        case REAPER_IR_OP_ADD_I64:
        case REAPER_IR_OP_SUB_I64:
        case REAPER_IR_OP_MUL_I64:
        case REAPER_IR_OP_DIV_I64:
        case REAPER_IR_OP_ADD_U32:
        case REAPER_IR_OP_SUB_U32:
        case REAPER_IR_OP_MUL_U32:
        case REAPER_IR_OP_DIV_U32:
        case REAPER_IR_OP_BIT_AND_I64:
        case REAPER_IR_OP_BIT_OR_I64:
        case REAPER_IR_OP_BIT_XOR_I64:
        case REAPER_IR_OP_SHL_I64:
        case REAPER_IR_OP_SHR_I64:
            if (!compact_reference(node.lhs, remap, &node.lhs, i, error) ||
                !compact_reference(node.rhs, remap, &node.rhs, i, error)) {
                goto cleanup;
            }
            break;
        case REAPER_IR_OP_CONST_I64:
        case REAPER_IR_OP_CONST_U32:
            break;
        default:
            (void)fail(error, i,
                "implosion refuses an opcode without an explicit purity rule");
            goto cleanup;
        }

        remap[i] = write_index;
        compacted[write_index] = node;
        ++write_index;
    }

    {
        ReaperIrModule result = { compacted, retained_count, input->source_bytes };
        if (!reaper_ir_verify(&result, error)) goto cleanup;
    }

    memcpy(output, compacted, retained_count * sizeof *output);
    *output_length = retained_count;
    *removed_nodes = input->length - retained_count;
    free(live);
    free(remap);
    free(compacted);
    return 1;

cleanup:
    free(live);
    free(remap);
    free(compacted);
    return 0;
}

int reaper_ir_optimize_executable(
    const ReaperIrModule *input,
    ReaperIrNode *output,
    size_t output_capacity,
    size_t *output_length,
    size_t max_iterations,
    ReaperOptimizationReport *report,
    size_t *removed_nodes,
    ReaperIrError *error
) {
    if (output_length != NULL) *output_length = 0U;
    if (removed_nodes != NULL) *removed_nodes = 0U;
    if (report != NULL) {
        report->iterations = 0U;
        report->folded_nodes = 0U;
        report->converged = 0;
    }
    if (input == NULL || output_length == NULL || removed_nodes == NULL ||
        report == NULL || (input->length != 0U && input->nodes == NULL)) {
        return fail(error, 0U,
            "input, output length, report and removal count are required");
    }
    if (input->length > SIZE_MAX / sizeof(ReaperIrNode)) {
        return fail(error, 0U, "IR module exceeds executable optimizer workspace limits");
    }

    ReaperIrNode *folded_nodes = NULL;
    if (input->length != 0U) {
        folded_nodes = malloc(input->length * sizeof *folded_nodes);
        if (folded_nodes == NULL) {
            return fail(error, 0U,
                "unable to allocate executable optimizer workspace");
        }
    }

    size_t folded_length = 0U;
    if (!reaper_ir_optimize_fixed_point(input, folded_nodes, input->length,
            &folded_length, max_iterations, report, error)) {
        free(folded_nodes);
        return 0;
    }

    ReaperIrModule folded = { folded_nodes, folded_length, input->source_bytes };
    int success = reaper_ir_implode(&folded, output, output_capacity,
        output_length, removed_nodes, error);
    free(folded_nodes);
    return success;
}
