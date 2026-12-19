#include "reaper/backend.h"

#include <inttypes.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define REAPER_TIR_BACKEND_OP_BIT(opcode) \
    (UINT32_C(1) << ((unsigned)(opcode) - 1u))

static const ReaperTypedIrBackendManifest typed_ir_host_manifest = {
    REAPER_HOST_C17_TYPED_IR_BACKEND_ID,
    REAPER_TIR_VERSION,
    REAPER_TIR_BACKEND_OP_BIT(REAPER_TIR_OP_CONST_I64) |
    REAPER_TIR_BACKEND_OP_BIT(REAPER_TIR_OP_ADD_I64) |
    REAPER_TIR_BACKEND_OP_BIT(REAPER_TIR_OP_SUB_I64) |
    REAPER_TIR_BACKEND_OP_BIT(REAPER_TIR_OP_MUL_I64) |
    REAPER_TIR_BACKEND_OP_BIT(REAPER_TIR_OP_COPY) |
    REAPER_TIR_BACKEND_OP_BIT(REAPER_TIR_OP_CONST_U32) |
    REAPER_TIR_BACKEND_OP_BIT(REAPER_TIR_OP_ADD_U32) |
    REAPER_TIR_BACKEND_OP_BIT(REAPER_TIR_OP_SUB_U32) |
    REAPER_TIR_BACKEND_OP_BIT(REAPER_TIR_OP_MUL_U32) |
    REAPER_TIR_BACKEND_OP_BIT(REAPER_TIR_OP_DIV_U32) |
    REAPER_TIR_BACKEND_OP_BIT(REAPER_TIR_OP_PARAMETER),
    REAPER_BACKEND_TIR_TERM_RETURN,
    1u
};

static ReaperImportStatus typed_backend_fail(
    ReaperImportError *error,
    ReaperImportStatus status,
    size_t index,
    const char *message,
    char *output,
    size_t output_capacity
) {
    if (output != NULL && output_capacity != 0u) output[0] = '\0';
    if (error != NULL) {
        error->status = status;
        error->instruction_index = index;
        (void)snprintf(error->message, sizeof(error->message), "%s", message);
    }
    return status;
}

static int append_text(char *output, size_t capacity, size_t *used,
                       const char *text) {
    size_t length = strlen(text);
    if (*used >= capacity || length >= capacity - *used) return 0;
    memcpy(output + *used, text, length);
    *used += length;
    output[*used] = '\0';
    return 1;
}

static int append_format(char *output, size_t capacity, size_t *used,
                         const char *format, ...) {
    va_list args;
    int written;
    if (*used >= capacity) return 0;
    va_start(args, format);
    written = vsnprintf(output + *used, capacity - *used, format, args);
    va_end(args);
    if (written < 0 || (size_t)written >= capacity - *used) return 0;
    *used += (size_t)written;
    return 1;
}

static int format_i64(int64_t value, char *output, size_t capacity) {
    if (value == INT64_MIN) {
        int written = snprintf(output, capacity, "INT64_MIN");
        return written > 0 && (size_t)written < capacity;
    }
    if (value < 0) {
        uint64_t magnitude = (uint64_t)(-(value + 1)) + UINT64_C(1);
        int written = snprintf(output, capacity, "(-INT64_C(%" PRIu64 "))", magnitude);
        return written > 0 && (size_t)written < capacity;
    }
    {
        int written = snprintf(output, capacity, "INT64_C(%" PRIu64 ")",
                               (uint64_t)value);
        return written > 0 && (size_t)written < capacity;
    }
}

static const ReaperTypedIrType *typed_ir_find_type(
    const ReaperTypedIrModule *module,
    uint32_t type_id
) {
    for (size_t i = 0u; i < module->type_count; ++i) {
        if (module->types[i].id == type_id) return &module->types[i];
    }
    return NULL;
}

static size_t typed_ir_find_value_index(
    const ReaperTypedIrModule *module,
    uint32_t value_id
) {
    for (size_t i = 0u; i < module->value_count; ++i) {
        if (module->values[i].id == value_id) return i;
    }
    return SIZE_MAX;
}

const ReaperTypedIrBackendManifest *reaper_backend_host_c17_typed_ir_manifest(void) {
    return &typed_ir_host_manifest;
}

/*
 * This is a deliberately bounded v1 lowering boundary:
 * one function and one basic block, returning i64 or u32. Typed i64/u32
 * parameters are lowered to explicit C parameters and PARAMETER SSA values.
 * The process ABI remains the responsibility of the selected host C compiler.
 */
ReaperImportStatus reaper_backend_host_c17_emit_typed_ir(
    const ReaperTypedIrModule *module,
    char *output,
    size_t output_capacity,
    size_t *output_bytes,
    ReaperImportError *error
) {
    ReaperTypedIrError verify_error;
    size_t used = 0u;
    size_t return_value_index;

    if (output_bytes != NULL) *output_bytes = 0u;
    if (output != NULL && output_capacity != 0u) output[0] = '\0';
    if (error != NULL) memset(error, 0, sizeof(*error));
    if (output == NULL || output_capacity == 0u || output_bytes == NULL ||
        module == NULL) {
        return typed_backend_fail(error, REAPER_IMPORT_INVALID_ARGUMENT, 0u,
                                  "typed module and bounded output buffer are required",
                                  output, output_capacity);
    }

    if (!reaper_typed_ir_verify(module, &verify_error)) {
        return typed_backend_fail(
            error,
            REAPER_IMPORT_VERIFICATION_ERROR,
            verify_error.item_index,
            verify_error.message,
            output,
            output_capacity
        );
    }

    if (module->function_count != 1u || module->block_count != 1u) {
        return typed_backend_fail(
            error,
            REAPER_IMPORT_UNSUPPORTED,
            0u,
            "host C17 Typed IR backend requires one function and one basic block",
            output,
            output_capacity
        );
    }

    const ReaperTypedIrFunction *function = &module->functions[0];
    const ReaperTypedIrBlock *block = &module->blocks[0];
    const ReaperTypedIrType *return_type =
        typed_ir_find_type(module, function->return_type_id);

    if (function->first_parameter != 0u ||
        function->parameter_count != module->parameter_count) {
        return typed_backend_fail(
            error,
            REAPER_IMPORT_UNSUPPORTED,
            0u,
            "host C17 Typed IR backend requires a contiguous parameter table owned by its only function",
            output,
            output_capacity
        );
    }
    for (size_t parameter_index = 0u;
         parameter_index < function->parameter_count;
         ++parameter_index) {
        const ReaperTypedIrParameter *parameter =
            &module->parameters[function->first_parameter + parameter_index];
        const ReaperTypedIrType *parameter_type =
            typed_ir_find_type(module, parameter->type_id);
        if (parameter_type == NULL ||
            (parameter_type->kind != REAPER_TIR_TYPE_I64 &&
             parameter_type->kind != REAPER_TIR_TYPE_U32)) {
            return typed_backend_fail(
                error,
                REAPER_IMPORT_UNSUPPORTED,
                parameter_index,
                "host C17 Typed IR backend supports only i64 and u32 parameters",
                output,
                output_capacity
            );
        }
    }
    if (function->block_count != 1u || function->entry_block_id != block->id ||
        block->terminator != REAPER_TIR_TERM_RETURN ||
        return_type == NULL ||
        (return_type->kind != REAPER_TIR_TYPE_I64 &&
         return_type->kind != REAPER_TIR_TYPE_U32)) {
        return typed_backend_fail(
            error,
            REAPER_IMPORT_UNSUPPORTED,
            0u,
            "host C17 Typed IR backend supports only single-block i64 or u32 returns",
            output,
            output_capacity
        );
    }

    return_value_index =
        typed_ir_find_value_index(module, block->operand_value_id);
    if (return_value_index == SIZE_MAX) {
        return typed_backend_fail(
            error,
            REAPER_IMPORT_VERIFICATION_ERROR,
            0u,
            "verified return value could not be resolved",
            output,
            output_capacity
        );
    }

    if (!append_text(output, output_capacity, &used,
        "#include <stdint.h>\n"
        "#include <limits.h>\n\n"
        "static int reaper_tir_add_i64(int64_t a, int64_t b, int64_t *out) {\n"
        "    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) return 0;\n"
        "    *out = a + b; return 1;\n"
        "}\n"
        "static int reaper_tir_sub_i64(int64_t a, int64_t b, int64_t *out) {\n"
        "    if ((b < 0 && a > INT64_MAX + b) || (b > 0 && a < INT64_MIN + b)) return 0;\n"
        "    *out = a - b; return 1;\n"
        "}\n"
        "static int reaper_tir_mul_i64(int64_t a, int64_t b, int64_t *out) {\n"
        "    if (a == 0 || b == 0) { *out = 0; return 1; }\n"
        "    if ((a == -1 && b == INT64_MIN) || (b == -1 && a == INT64_MIN)) return 0;\n"
        "    if (a > 0) {\n"
        "        if ((b > 0 && a > INT64_MAX / b) || (b < 0 && b < INT64_MIN / a)) return 0;\n"
        "    } else {\n"
        "        if ((b > 0 && a < INT64_MIN / b) || (b < 0 && a < INT64_MAX / b)) return 0;\n"
        "    }\n"
        "    *out = a * b; return 1;\n"
        "}\n"
        "static int reaper_tir_add_u32(uint32_t a, uint32_t b, uint32_t *out) {\n"
        "    if (a > UINT32_MAX - b) return 0;\n"
        "    *out = a + b; return 1;\n"
        "}\n"
        "static int reaper_tir_sub_u32(uint32_t a, uint32_t b, uint32_t *out) {\n"
        "    if (a < b) return 0;\n"
        "    *out = a - b; return 1;\n"
        "}\n"
        "static int reaper_tir_mul_u32(uint32_t a, uint32_t b, uint32_t *out) {\n"
        "    if (b != 0u && a > UINT32_MAX / b) return 0;\n"
        "    *out = a * b; return 1;\n"
        "}\n"
        "static int reaper_tir_div_u32(uint32_t a, uint32_t b, uint32_t *out) {\n"
        "    if (b == 0u) return 0;\n"
        "    *out = a / b; return 1;\n"
        "}\n\n"
        "int reaper_generated_typed_ir_entry(int64_t *result")) {
        return typed_backend_fail(error, REAPER_IMPORT_CAPACITY_EXCEEDED, 0u,
                                  "typed C17 output buffer is too small",
                                  output, output_capacity);
    }

    for (size_t parameter_index = 0u;
         parameter_index < function->parameter_count;
         ++parameter_index) {
        const ReaperTypedIrParameter *parameter =
            &module->parameters[function->first_parameter + parameter_index];
        const ReaperTypedIrType *parameter_type =
            typed_ir_find_type(module, parameter->type_id);
        const char *parameter_c_type =
            parameter_type->kind == REAPER_TIR_TYPE_U32 ? "uint32_t" : "int64_t";
        if (!append_format(output, output_capacity, &used,
                           ", %s arg%zu", parameter_c_type, parameter_index)) {
            return typed_backend_fail(error, REAPER_IMPORT_CAPACITY_EXCEEDED,
                                      parameter_index,
                                      "typed C17 output buffer is too small",
                                      output, output_capacity);
        }
    }
    if (!append_text(output, output_capacity, &used,
                     ") {\n    if (result == 0) return 0;\n")) {
        return typed_backend_fail(error, REAPER_IMPORT_CAPACITY_EXCEEDED,
                                  function->parameter_count,
                                  "typed C17 output buffer is too small",
                                  output, output_capacity);
    }

    for (size_t i = 0u; i < module->value_count; ++i) {
        const ReaperTypedIrValue *value = &module->values[i];
        const ReaperTypedIrType *value_type =
            typed_ir_find_type(module, value->type_id);
        const char *c_type;
        if (value_type == NULL ||
            (value_type->kind != REAPER_TIR_TYPE_I64 &&
             value_type->kind != REAPER_TIR_TYPE_U32)) {
            return typed_backend_fail(error, REAPER_IMPORT_UNSUPPORTED, i,
                                      "host C17 Typed IR backend supports only i64 and u32 values",
                                      output, output_capacity);
        }
        c_type = value_type->kind == REAPER_TIR_TYPE_U32 ? "uint32_t" : "int64_t";

        if (value->opcode == REAPER_TIR_OP_PARAMETER) {
            size_t parameter_index = (size_t)value->immediate;
            if (parameter_index >= function->parameter_count ||
                module->parameters[function->first_parameter + parameter_index].type_id !=
                    value->type_id) {
                return typed_backend_fail(error, REAPER_IMPORT_VERIFICATION_ERROR,
                                          i,
                                          "Typed IR parameter value could not be mapped to its declared argument",
                                          output, output_capacity);
            }
            if (!append_format(output, output_capacity, &used,
                               "    %s v%zu = arg%zu;\n",
                               c_type, i, parameter_index)) {
                return typed_backend_fail(error, REAPER_IMPORT_CAPACITY_EXCEEDED,
                                          i,
                                          "typed C17 output buffer is too small",
                                          output, output_capacity);
            }
        } else if (value->opcode == REAPER_TIR_OP_CONST_I64) {
            char literal[64];
            if (!format_i64(value->immediate, literal, sizeof(literal)) ||
                !append_format(output, output_capacity, &used,
                               "    int64_t v%zu = %s;\n", i, literal)) {
                return typed_backend_fail(error, REAPER_IMPORT_CAPACITY_EXCEEDED, i,
                                          "typed C17 output buffer is too small",
                                          output, output_capacity);
            }
        } else if (value->opcode == REAPER_TIR_OP_CONST_U32) {
            if (!append_format(output, output_capacity, &used,
                               "    uint32_t v%zu = UINT32_C(%" PRIu32 ");\n",
                               i, (uint32_t)value->immediate)) {
                return typed_backend_fail(error, REAPER_IMPORT_CAPACITY_EXCEEDED, i,
                                          "typed C17 output buffer is too small",
                                          output, output_capacity);
            }
        } else if (value->opcode == REAPER_TIR_OP_COPY) {
            size_t operand = typed_ir_find_value_index(module, value->lhs);
            if (operand == SIZE_MAX ||
                !append_format(output, output_capacity, &used,
                               "    %s v%zu = v%zu;\n", c_type, i, operand)) {
                return typed_backend_fail(error, REAPER_IMPORT_CAPACITY_EXCEEDED, i,
                                          "typed C17 output buffer is too small",
                                          output, output_capacity);
            }
        } else {
            const char *helper = NULL;
            if (value->opcode == REAPER_TIR_OP_ADD_I64) helper = "reaper_tir_add_i64";
            else if (value->opcode == REAPER_TIR_OP_SUB_I64) helper = "reaper_tir_sub_i64";
            else if (value->opcode == REAPER_TIR_OP_MUL_I64) helper = "reaper_tir_mul_i64";
            else if (value->opcode == REAPER_TIR_OP_ADD_U32) helper = "reaper_tir_add_u32";
            else if (value->opcode == REAPER_TIR_OP_SUB_U32) helper = "reaper_tir_sub_u32";
            else if (value->opcode == REAPER_TIR_OP_MUL_U32) helper = "reaper_tir_mul_u32";
            else if (value->opcode == REAPER_TIR_OP_DIV_U32) helper = "reaper_tir_div_u32";
            if (helper == NULL) {
                return typed_backend_fail(error, REAPER_IMPORT_UNSUPPORTED, i,
                                          "host C17 backend does not implement this Typed IR opcode",
                                          output, output_capacity);
            }
            size_t lhs = typed_ir_find_value_index(module, value->lhs);
            size_t rhs = typed_ir_find_value_index(module, value->rhs);
            if (lhs == SIZE_MAX || rhs == SIZE_MAX ||
                !append_format(output, output_capacity, &used,
                               "    %s v%zu;\n"
                               "    if (!%s(v%zu, v%zu, &v%zu)) return 0;\n",
                               c_type, i, helper, lhs, rhs, i)) {
                return typed_backend_fail(error, REAPER_IMPORT_CAPACITY_EXCEEDED, i,
                                          "typed C17 output buffer is too small",
                                          output, output_capacity);
            }
        }
    }

    if (!append_format(output, output_capacity, &used,
                       return_type->kind == REAPER_TIR_TYPE_U32
                           ? "    *result = (int64_t)v%zu;\n    return 1;\n}\n"
                           : "    *result = v%zu;\n    return 1;\n}\n",
                       return_value_index)) {
        return typed_backend_fail(error, REAPER_IMPORT_CAPACITY_EXCEEDED,
                                  module->value_count,
                                  "typed C17 output buffer is too small",
                                  output, output_capacity);
    }

    *output_bytes = used;
    if (error != NULL) {
        error->status = REAPER_IMPORT_OK;
        error->instruction_index = 0u;
        error->message[0] = '\0';
    }
    return REAPER_IMPORT_OK;
}
