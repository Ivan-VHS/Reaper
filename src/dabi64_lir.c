#include "reaper/dabi64_lir.h"

#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REAPER_DABI_LIR_NO_SLOT UINT64_MAX

typedef struct ReaperDabiLirExecution {
    ReaperDabiRuntime *runtime;
    const ReaperDabiLirProgram *program;
    uint64_t steps;
    ReaperDabiLirError *error;
} ReaperDabiLirExecution;

static ReaperDabiStatus lir_fail(
    ReaperDabiLirError *error,
    uint64_t index,
    uint32_t function_id,
    ReaperDabiStatus status,
    const char *message
) {
    if (error != NULL && error->message[0] == '\0') {
        error->instruction_index = index;
        error->function_id = function_id;
        error->status = status;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return status;
}

static char *lir_copy_text(const char *text) {
    size_t length;
    char *copy;
    if (text == NULL) text = "";
    length = strlen(text);
    if (length == SIZE_MAX) return NULL;
    copy = malloc(length + 1U);
    if (copy != NULL) memcpy(copy, text, length + 1U);
    return copy;
}

static int add_i64(int64_t left, int64_t right, int64_t *result) {
    if ((right > 0 && left > INT64_MAX - right) ||
        (right < 0 && left < INT64_MIN - right)) return 0;
    *result = left + right;
    return 1;
}

static int sub_i64(int64_t left, int64_t right, int64_t *result) {
    if ((right < 0 && left > INT64_MAX + right) ||
        (right > 0 && left < INT64_MIN + right)) return 0;
    *result = left - right;
    return 1;
}

static int mul_i64(int64_t left, int64_t right, int64_t *result) {
    if (left == 0 || right == 0) {
        *result = 0;
        return 1;
    }
    if ((left == -1 && right == INT64_MIN) ||
        (right == -1 && left == INT64_MIN)) return 0;
    if (left > 0) {
        if ((right > 0 && left > INT64_MAX / right) ||
            (right < 0 && right < INT64_MIN / left)) return 0;
    } else {
        if ((right > 0 && left < INT64_MIN / right) ||
            (right < 0 && left < INT64_MAX / right)) return 0;
    }
    *result = left * right;
    return 1;
}

static int parse_i64_text(const char *text, int64_t *value) {
    char *end = NULL;
    long long parsed;
    if (text == NULL || value == NULL || text[0] == '\0') return 0;
    errno = 0;
    parsed = strtoll(text, &end, 10);
    if (errno == ERANGE || end == text || end == NULL || *end != '\0')
        return 0;
    *value = (int64_t)parsed;
    return 1;
}

static uint32_t builtin_from_name(const char *name) {
    if (name == NULL) return REAPER_DABI_LIR_BUILTIN_INVALID;
    if (strcmp(name, "range") == 0) return REAPER_DABI_LIR_BUILTIN_RANGE;
    if (strcmp(name, "size") == 0) return REAPER_DABI_LIR_BUILTIN_SIZE;
    if (strcmp(name, "len") == 0) return REAPER_DABI_LIR_BUILTIN_LEN;
    if (strcmp(name, "text") == 0) return REAPER_DABI_LIR_BUILTIN_TEXT;
    if (strcmp(name, "to_str") == 0) return REAPER_DABI_LIR_BUILTIN_TO_STR;
    if (strcmp(name, "push") == 0) return REAPER_DABI_LIR_BUILTIN_PUSH;
    if (strcmp(name, "concat") == 0) return REAPER_DABI_LIR_BUILTIN_CONCAT;
    if (strcmp(name, "extend") == 0) return REAPER_DABI_LIR_BUILTIN_EXTEND;
    if (strcmp(name, "first") == 0) return REAPER_DABI_LIR_BUILTIN_FIRST;
    if (strcmp(name, "rest") == 0) return REAPER_DABI_LIR_BUILTIN_REST;
    if (strcmp(name, "sum") == 0) return REAPER_DABI_LIR_BUILTIN_SUM;
    if (strcmp(name, "map") == 0) return REAPER_DABI_LIR_BUILTIN_MAP;
    if (strcmp(name, "keep") == 0) return REAPER_DABI_LIR_BUILTIN_KEEP;
    if (strcmp(name, "filter") == 0) return REAPER_DABI_LIR_BUILTIN_FILTER;
    if (strcmp(name, "fold") == 0) return REAPER_DABI_LIR_BUILTIN_FOLD;
    if (strcmp(name, "reduce") == 0) return REAPER_DABI_LIR_BUILTIN_REDUCE;
    return REAPER_DABI_LIR_BUILTIN_INVALID;
}

const char *reaper_dabi_lir_builtin_name(uint32_t builtin_id) {
    switch (builtin_id) {
    case REAPER_DABI_LIR_BUILTIN_RANGE: return "range";
    case REAPER_DABI_LIR_BUILTIN_SIZE: return "size";
    case REAPER_DABI_LIR_BUILTIN_LEN: return "len";
    case REAPER_DABI_LIR_BUILTIN_TEXT: return "text";
    case REAPER_DABI_LIR_BUILTIN_TO_STR: return "to_str";
    case REAPER_DABI_LIR_BUILTIN_PUSH: return "push";
    case REAPER_DABI_LIR_BUILTIN_CONCAT: return "concat";
    case REAPER_DABI_LIR_BUILTIN_EXTEND: return "extend";
    case REAPER_DABI_LIR_BUILTIN_FIRST: return "first";
    case REAPER_DABI_LIR_BUILTIN_REST: return "rest";
    case REAPER_DABI_LIR_BUILTIN_SUM: return "sum";
    case REAPER_DABI_LIR_BUILTIN_MAP: return "map";
    case REAPER_DABI_LIR_BUILTIN_KEEP: return "keep";
    case REAPER_DABI_LIR_BUILTIN_FILTER: return "filter";
    case REAPER_DABI_LIR_BUILTIN_FOLD: return "fold";
    case REAPER_DABI_LIR_BUILTIN_REDUCE: return "reduce";
    default: return "invalid";
    }
}

static uint32_t function_by_symbol(
    const ReaperLirModule *module,
    uint32_t symbol_id
) {
    for (size_t i = 0U; i < module->function_count; ++i) {
        if (module->functions[i].symbol_id == symbol_id)
            return (uint32_t)i;
    }
    return UINT32_MAX;
}

static const ReaperLirInstruction *find_value_producer(
    const ReaperLirModule *module,
    uint32_t function_id,
    uint32_t value_id
) {
    if (function_id >= module->function_count) return NULL;
    const ReaperLirFunction *function = &module->functions[function_id];
    size_t block_end = (size_t)function->first_block + function->block_count;
    for (size_t block_id = function->first_block; block_id < block_end; ++block_id) {
        const ReaperLirBlock *block = &module->blocks[block_id];
        size_t order_end = (size_t)block->first_instruction + block->instruction_count;
        for (size_t order = block->first_instruction;
             block->instruction_count != 0U && order < order_end; ++order) {
            uint32_t instruction_id = module->instruction_order[order];
            const ReaperLirInstruction *instruction =
                &module->instructions[instruction_id];
            if (instruction->destination == value_id)
                return instruction;
        }
    }
    return NULL;
}

static int binary_operator_supported(const char *op) {
    static const char *const supported[] = {
        "+", "-", "*", "//", "%", "==", "!=", "<", "<=", ">", ">=", "++"
    };
    if (op == NULL) return 0;
    for (size_t i = 0U; i < sizeof supported / sizeof supported[0]; ++i) {
        if (strcmp(op, supported[i]) == 0) return 1;
    }
    return 0;
}

static ReaperDabiStatus lower_one_instruction(
    const ReaperLirModule *source,
    uint32_t owner_function,
    uint32_t source_instruction_id,
    ReaperDabiLirInstruction *output,
    ReaperDabiLirProgram *program,
    ReaperDabiLirError *error
) {
    const ReaperLirInstruction *instruction =
        &source->instructions[source_instruction_id];
    memset(output, 0, sizeof *output);
    output->function_id = UINT32_MAX;
    output->builtin_id = REAPER_DABI_LIR_BUILTIN_INVALID;
    output->destination = instruction->destination;
    output->left = instruction->left;
    output->right = instruction->right;
    output->slot_id = instruction->slot_id;
    output->operand_offset = instruction->operand_offset;
    output->operand_count = instruction->operand_count;
    output->type_id = (uint32_t)instruction->type;
    output->text_length = instruction->text != NULL
        ? (uint64_t)strlen(instruction->text) : 0U;
    output->text = program->owned_text[program->owned_text_count];
    if (instruction->text != NULL) {
        char *copy = lir_copy_text(instruction->text);
        if (copy == NULL)
            return lir_fail(error, source_instruction_id, owner_function,
                REAPER_DABI_OUT_OF_MEMORY, "unable to copy LIR instruction text");
        program->owned_text[program->owned_text_count++] = copy;
        output->text = copy;
    } else {
        output->text = "";
    }

    switch (instruction->opcode) {
    case REAPER_LIR_CONST:
        output->opcode = REAPER_DABI_LIR_CONST;
        if (instruction->type != REAPER_HIR_TYPE_I64 &&
            instruction->type != REAPER_HIR_TYPE_BOOL &&
            instruction->type != REAPER_HIR_TYPE_STRING &&
            instruction->type != REAPER_HIR_TYPE_UNIT) {
            return lir_fail(error, source_instruction_id, owner_function,
                REAPER_DABI_UNSUPPORTED, "DABI64 LIR currently supports i64, boolean, text and unit constants");
        }
        break;
    case REAPER_LIR_FUNCTION_REF:
        output->opcode = REAPER_DABI_LIR_FUNCTION_REF;
        output->function_id = function_by_symbol(source, instruction->symbol_id);
        if (output->function_id == UINT32_MAX)
            return lir_fail(error, source_instruction_id, owner_function,
                REAPER_DABI_INVALID_ARGUMENT, "LIR function reference has no function-table entry");
        break;
    case REAPER_LIR_BUILTIN_REF:
        output->opcode = REAPER_DABI_LIR_BUILTIN_REF;
        output->builtin_id = builtin_from_name(instruction->text);
        if (output->builtin_id == REAPER_DABI_LIR_BUILTIN_INVALID)
            return lir_fail(error, source_instruction_id, owner_function,
                REAPER_DABI_UNSUPPORTED, "built-in is not present in the native DABI64 runtime profile");
        break;
    case REAPER_LIR_LOAD_SLOT:
        output->opcode = REAPER_DABI_LIR_LOAD_SLOT;
        break;
    case REAPER_LIR_STORE_SLOT:
        output->opcode = REAPER_DABI_LIR_STORE_SLOT;
        break;
    case REAPER_LIR_UNARY:
        output->opcode = REAPER_DABI_LIR_UNARY;
        break;
    case REAPER_LIR_BINARY:
        if (!binary_operator_supported(instruction->text))
            return lir_fail(error, source_instruction_id, owner_function,
                REAPER_DABI_UNSUPPORTED,
                "binary operator needs unsupported native semantics or lazy CFG lowering");
        output->opcode = REAPER_DABI_LIR_BINARY;
        break;
    case REAPER_LIR_LIST:
        output->opcode = REAPER_DABI_LIR_LIST;
        break;
    case REAPER_LIR_INDEX:
        output->opcode = REAPER_DABI_LIR_INDEX;
        break;
    case REAPER_LIR_CALL:
    case REAPER_LIR_PIPE_CALL: {
        const ReaperLirInstruction *callee = find_value_producer(
            source, owner_function, instruction->left);
        if (callee == NULL)
            return lir_fail(error, source_instruction_id, owner_function,
                REAPER_DABI_INVALID_ARGUMENT, "call target has no verified LIR producer");
        output->opcode = REAPER_DABI_LIR_CALL;
        if (callee->opcode == REAPER_LIR_FUNCTION_REF) {
            output->function_id = function_by_symbol(source, callee->symbol_id);
            if (output->function_id == UINT32_MAX)
                return lir_fail(error, source_instruction_id, owner_function,
                    REAPER_DABI_INVALID_ARGUMENT, "direct call target is missing from the LIR function table");
        } else if (callee->opcode == REAPER_LIR_BUILTIN_REF) {
            output->builtin_id = builtin_from_name(callee->text);
            if (output->builtin_id == REAPER_DABI_LIR_BUILTIN_INVALID)
                return lir_fail(error, source_instruction_id, owner_function,
                    REAPER_DABI_UNSUPPORTED, "dynamic built-in is not implemented by the DABI64 runtime profile");
        } else {
            return lir_fail(error, source_instruction_id, owner_function,
                REAPER_DABI_UNSUPPORTED, "indirect or dynamically loaded function calls are not supported by this DABI64 profile");
        }
        break;
    }
    case REAPER_LIR_EMIT:
        output->opcode = REAPER_DABI_LIR_EMIT;
        break;
    case REAPER_LIR_DROP:
        output->opcode = REAPER_DABI_LIR_DROP;
        break;
    case REAPER_LIR_ITER_INIT:
        output->opcode = REAPER_DABI_LIR_ITER_INIT;
        break;
    case REAPER_LIR_ITER_NEXT:
        output->opcode = REAPER_DABI_LIR_ITER_NEXT;
        break;
    case REAPER_LIR_ITER_CURRENT:
        output->opcode = REAPER_DABI_LIR_ITER_CURRENT;
        break;
    default:
        return lir_fail(error, source_instruction_id, owner_function,
            REAPER_DABI_UNSUPPORTED, "unknown LIR opcode in DABI64 lowering");
    }
    return REAPER_DABI_OK;
}

void reaper_dabi_lir_program_free(ReaperDabiLirProgram *program) {
    if (program == NULL) return;
    if (program->owned_text != NULL) {
        for (uint64_t i = 0U; i < program->owned_text_count; ++i)
            free(program->owned_text[i]);
    }
    if (program->functions != NULL) {
        for (uint64_t i = 0U; i < program->function_count; ++i)
            free((void *)program->functions[i].name);
    }
    free(program->owned_text);
    free(program->instructions);
    free(program->functions);
    free(program->operands);
    free(program->parameter_slots);
    memset(program, 0, sizeof *program);
}

ReaperDabiStatus reaper_dabi_lower_lir(
    const ReaperLirModule *module,
    uint64_t step_limit,
    uint32_t call_depth_limit,
    ReaperDabiLirProgram *program_out,
    ReaperDabiLirError *error
) {
    uint64_t *block_pc = NULL;
    uint64_t total_instructions = 0U;
    uint64_t total_text_bytes = 0U;
    uint64_t output_pc = 0U;
    ReaperLirError lir_error = {0U, {0}};
    if (program_out != NULL) memset(program_out, 0, sizeof *program_out);
    if (error != NULL) {
        error->instruction_index = 0U;
        error->function_id = 0U;
        error->status = REAPER_DABI_OK;
        error->message[0] = '\0';
    }
    if (module == NULL || program_out == NULL || step_limit == 0U ||
        call_depth_limit == 0U || call_depth_limit > REAPER_DABI64_RUNTIME_MAX_DEPTH)
        return lir_fail(error, 0U, 0U, REAPER_DABI_INVALID_ARGUMENT,
                        "verified LIR output, a positive step limit and bounded call depth are required");
    if (!reaper_lir_verify(module, &lir_error))
        return lir_fail(error, (uint64_t)lir_error.node_index, 0U,
            REAPER_DABI_INVALID_ARGUMENT, lir_error.message);
    if (module->function_count == 0U || module->functions == NULL ||
        module->functions[0].name == NULL ||
        strcmp(module->functions[0].name, "dak_main") != 0)
        return lir_fail(error, 0U, 0U, REAPER_DABI_INVALID_ARGUMENT,
            "verified LIR module must place dak_main at entry function index zero");
    for (size_t i = 0U; i < module->instruction_count; ++i) {
        const char *text = module->instructions[i].text;
        if (text != NULL) {
            size_t length = strlen(text);
            if ((uint64_t)length > REAPER_DABI_LIR_MAX_TEXT_BYTES -
                    total_text_bytes)
                return lir_fail(error, i, 0U, REAPER_DABI_RANGE_ERROR,
                    "LIR text constants exceed the DABI64 module text limit");
            total_text_bytes += (uint64_t)length;
        }
    }
    for (size_t i = 0U; i < module->function_count; ++i) {
        const char *name = module->functions[i].name;
        size_t length = name != NULL ? strlen(name) : 0U;
        if ((uint64_t)length > REAPER_DABI_LIR_MAX_TEXT_BYTES -
                total_text_bytes)
            return lir_fail(error, i, (uint32_t)i, REAPER_DABI_RANGE_ERROR,
                "LIR function names exceed the DABI64 module text limit");
        total_text_bytes += (uint64_t)length;
    }
    if (module->function_count == 0U ||
        module->function_count > REAPER_DABI_LIR_MAX_FUNCTIONS ||
        module->block_count > REAPER_DABI_LIR_MAX_INSTRUCTIONS ||
        module->instruction_count > REAPER_DABI_LIR_MAX_INSTRUCTIONS ||
        module->operand_count > REAPER_DABI_LIR_MAX_INSTRUCTIONS ||
        module->parameter_count > REAPER_DABI_LIR_MAX_INSTRUCTIONS)
        return lir_fail(error, 0U, 0U, REAPER_DABI_RANGE_ERROR,
                        "verified LIR exceeds DABI64 module limits");

    if (module->block_count > SIZE_MAX / sizeof *block_pc)
        return lir_fail(error, 0U, 0U, REAPER_DABI_RANGE_ERROR,
                        "LIR block table exceeds addressable memory");
    block_pc = calloc(module->block_count, sizeof *block_pc);
    if (block_pc == NULL)
        return lir_fail(error, 0U, 0U, REAPER_DABI_OUT_OF_MEMORY,
                        "unable to allocate DABI64 block map");

    for (size_t block_id = 0U; block_id < module->block_count; ++block_id) {
        if (total_instructions > UINT64_MAX -
                (uint64_t)module->blocks[block_id].instruction_count - 1U) {
            free(block_pc);
            return lir_fail(error, block_id, module->blocks[block_id].function_id,
                REAPER_DABI_RANGE_ERROR, "lowered DABI64 instruction count overflows");
        }
        total_instructions +=
            (uint64_t)module->blocks[block_id].instruction_count + 1U;
    }
    if (total_instructions == 0U ||
        total_instructions > REAPER_DABI_LIR_MAX_INSTRUCTIONS ||
        total_instructions > SIZE_MAX / sizeof *program_out->instructions) {
        free(block_pc);
        return lir_fail(error, 0U, 0U, REAPER_DABI_RANGE_ERROR,
                        "lowered DABI64 program exceeds the instruction limit");
    }

    program_out->version = REAPER_DABI_LIR_VERSION;
    program_out->entry_function = 0U;
    program_out->call_depth_limit = call_depth_limit;
    program_out->step_limit = step_limit;
    program_out->function_count = (uint64_t)module->function_count;
    program_out->instruction_count = total_instructions;
    program_out->operand_count = (uint64_t)module->operand_count;
    program_out->parameter_count = (uint64_t)module->parameter_count;
    program_out->instructions = calloc((size_t)total_instructions,
        sizeof *program_out->instructions);
    program_out->functions = calloc(module->function_count,
        sizeof *program_out->functions);
    program_out->operands = module->operand_count == 0U ? NULL :
        malloc(module->operand_count * sizeof *program_out->operands);
    program_out->parameter_slots = module->parameter_count == 0U ? NULL :
        malloc(module->parameter_count * sizeof *program_out->parameter_slots);
    program_out->owned_text = calloc(
        module->instruction_count + module->function_count + 1U,
        sizeof *program_out->owned_text);
    if (program_out->instructions == NULL || program_out->functions == NULL ||
        (module->operand_count != 0U && program_out->operands == NULL) ||
        (module->parameter_count != 0U && program_out->parameter_slots == NULL) ||
        program_out->owned_text == NULL) {
        free(block_pc);
        reaper_dabi_lir_program_free(program_out);
        return lir_fail(error, 0U, 0U, REAPER_DABI_OUT_OF_MEMORY,
                        "unable to allocate lowered DABI64 module tables");
    }
    if (module->operand_count != 0U) {
        for (size_t i = 0U; i < module->operand_count; ++i)
            program_out->operands[i] = module->operands[i];
    }
    if (module->parameter_count != 0U) {
        for (size_t i = 0U; i < module->parameter_count; ++i)
            program_out->parameter_slots[i] = module->parameter_slots[i];
    }

    for (size_t function_id = 0U; function_id < module->function_count; ++function_id) {
        const ReaperLirFunction *source = &module->functions[function_id];
        ReaperDabiLirFunction *target = &program_out->functions[function_id];
        target->name = lir_copy_text(source->name);
        if (target->name == NULL) {
            free(block_pc);
            reaper_dabi_lir_program_free(program_out);
            return lir_fail(error, function_id, (uint32_t)function_id,
                REAPER_DABI_OUT_OF_MEMORY, "unable to copy DABI64 function name");
        }
        target->first_pc = total_instructions;
        target->entry_pc = 0U;
        target->vreg_count = source->vreg_count;
        target->local_count = source->local_count;
        target->parameter_offset = source->parameter_offset;
        target->parameter_count = source->parameter_count;
        target->instruction_count = 0U;
    }

    total_instructions = 0U;
    for (size_t function_id = 0U; function_id < module->function_count; ++function_id) {
        const ReaperLirFunction *function = &module->functions[function_id];
        ReaperDabiLirFunction *target = &program_out->functions[function_id];
        size_t block_end = (size_t)function->first_block + function->block_count;
        target->first_pc = total_instructions;
        for (size_t block_id = function->first_block; block_id < block_end; ++block_id) {
            const ReaperLirBlock *block = &module->blocks[block_id];
            block_pc[block_id] = total_instructions;
            total_instructions += (uint64_t)block->instruction_count + 1U;
            target->instruction_count += (uint64_t)block->instruction_count + 1U;
        }
        target->entry_pc = block_pc[function->entry_block];
    }

    for (size_t function_id = 0U; function_id < module->function_count; ++function_id) {
        const ReaperLirFunction *function = &module->functions[function_id];
        size_t block_end = (size_t)function->first_block + function->block_count;
        for (size_t block_id = function->first_block; block_id < block_end; ++block_id) {
            const ReaperLirBlock *block = &module->blocks[block_id];
            for (size_t order = block->first_instruction;
                 block->instruction_count != 0U &&
                 order < (size_t)block->first_instruction + block->instruction_count;
                 ++order) {
                uint32_t instruction_id = module->instruction_order[order];
                ReaperDabiStatus status = lower_one_instruction(
                    module, (uint32_t)function_id, instruction_id,
                    &program_out->instructions[output_pc++],
                    program_out, error
                );
                if (status != REAPER_DABI_OK) {
                    free(block_pc);
                    reaper_dabi_lir_program_free(program_out);
                    return status;
                }
            }

            ReaperDabiLirInstruction *terminator =
                &program_out->instructions[output_pc++];
            memset(terminator, 0, sizeof *terminator);
            terminator->destination = REAPER_DABI_LIR_NO_SLOT;
            terminator->left = block->terminator_value;
            terminator->right = REAPER_DABI_LIR_NO_SLOT;
            terminator->slot_id = REAPER_DABI_LIR_NO_SLOT;
            terminator->operand_offset = 0U;
            terminator->operand_count = 0U;
            switch (block->terminator) {
            case REAPER_LIR_TERM_JUMP:
                terminator->opcode = REAPER_DABI_LIR_JUMP;
                terminator->target_true = block_pc[block->target_true];
                break;
            case REAPER_LIR_TERM_BRANCH:
                terminator->opcode = REAPER_DABI_LIR_BRANCH;
                terminator->target_true = block_pc[block->target_true];
                terminator->target_false = block_pc[block->target_false];
                break;
            case REAPER_LIR_TERM_RETURN:
                terminator->opcode = REAPER_DABI_LIR_RETURN;
                break;
            default:
                free(block_pc);
                reaper_dabi_lir_program_free(program_out);
                return lir_fail(error, output_pc - 1U, (uint32_t)function_id,
                    REAPER_DABI_INVALID_ARGUMENT, "LIR block has an invalid terminator");
            }
        }
    }
    free(block_pc);
    program_out->instruction_count = output_pc;
    return reaper_dabi_lir_program_verify(program_out, error);
}

static int utf8_next(
    const uint8_t *bytes,
    uint64_t length,
    uint64_t offset,
    uint64_t *next_offset
) {
    uint8_t first;
    uint64_t width;
    uint32_t codepoint;
    if (bytes == NULL || next_offset == NULL || offset >= length) return 0;
    first = bytes[(size_t)offset];
    if (first < 0x80U) {
        *next_offset = offset + 1U;
        return 1;
    }
    if (first >= 0xC2U && first <= 0xDFU) {
        width = 2U;
        codepoint = (uint32_t)(first & 0x1FU);
    } else if (first >= 0xE0U && first <= 0xEFU) {
        width = 3U;
        codepoint = (uint32_t)(first & 0x0FU);
    } else if (first >= 0xF0U && first <= 0xF4U) {
        width = 4U;
        codepoint = (uint32_t)(first & 0x07U);
    } else {
        return 0;
    }
    if (width > length - offset) return 0;
    for (uint64_t i = 1U; i < width; ++i) {
        uint8_t next = bytes[(size_t)(offset + i)];
        if ((next & 0xC0U) != 0x80U) return 0;
        codepoint = (codepoint << 6U) | (uint32_t)(next & 0x3FU);
    }
    if ((width == 2U && codepoint < 0x80U) ||
        (width == 3U && codepoint < 0x800U) ||
        (width == 4U && codepoint < 0x10000U) ||
        (codepoint >= 0xD800U && codepoint <= 0xDFFFU) ||
        codepoint > 0x10FFFFU)
        return 0;
    *next_offset = offset + width;
    return 1;
}

static ReaperDabiStatus string_codepoint_length(
    const ReaperDabiValue *value,
    uint64_t *count
) {
    const uint8_t *bytes = NULL;
    uint64_t length = 0U;
    uint64_t offset = 0U;
    uint64_t total = 0U;
    ReaperDabiStatus status = reaper_dabi_string_view(value, &bytes, &length);
    if (status != REAPER_DABI_OK) return status;
    while (offset < length) {
        uint64_t next = 0U;
        if (!utf8_next(bytes, length, offset, &next))
            return REAPER_DABI_INVALID_VALUE;
        offset = next;
        if (total == UINT64_MAX) return REAPER_DABI_RANGE_ERROR;
        ++total;
    }
    *count = total;
    return REAPER_DABI_OK;
}

static ReaperDabiStatus string_index(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *value,
    int64_t index,
    ReaperDabiValue *result
) {
    const uint8_t *bytes = NULL;
    uint64_t byte_length = 0U;
    uint64_t codepoints = 0U;
    uint64_t offset = 0U;
    uint64_t current = 0U;
    uint64_t normalized = 0U;
    ReaperDabiStatus status = reaper_dabi_string_view(value, &bytes, &byte_length);
    if (status != REAPER_DABI_OK) return status;
    status = string_codepoint_length(value, &codepoints);
    if (status != REAPER_DABI_OK) return status;
    if (index < 0) {
        uint64_t magnitude = (uint64_t)(-(index + 1)) + 1U;
        if (magnitude > codepoints) return REAPER_DABI_RANGE_ERROR;
        normalized = codepoints - magnitude;
    } else {
        normalized = (uint64_t)index;
    }
    if (normalized >= codepoints) return REAPER_DABI_RANGE_ERROR;
    while (current < normalized) {
        if (!utf8_next(bytes, byte_length, offset, &offset))
            return REAPER_DABI_INVALID_VALUE;
        ++current;
    }
    uint64_t end = 0U;
    if (!utf8_next(bytes, byte_length, offset, &end))
        return REAPER_DABI_INVALID_VALUE;
    return reaper_dabi_string_new(runtime, bytes + (size_t)offset,
        end - offset, result);
}

static int string_compare(
    const ReaperDabiValue *left,
    const ReaperDabiValue *right,
    int *comparison
) {
    const uint8_t *left_bytes = NULL;
    const uint8_t *right_bytes = NULL;
    uint64_t left_length = 0U;
    uint64_t right_length = 0U;
    uint64_t shared;
    int order;
    if (reaper_dabi_string_view(left, &left_bytes, &left_length) != REAPER_DABI_OK ||
        reaper_dabi_string_view(right, &right_bytes, &right_length) != REAPER_DABI_OK)
        return 0;
    shared = left_length < right_length ? left_length : right_length;
    order = shared != 0U ? memcmp(left_bytes, right_bytes, (size_t)shared) : 0;
    if (order == 0) {
        if (left_length < right_length) order = -1;
        else if (left_length > right_length) order = 1;
    }
    *comparison = order < 0 ? -1 : order > 0 ? 1 : 0;
    return 1;
}

static ReaperDabiStatus constant_value(
    ReaperDabiRuntime *runtime,
    const ReaperDabiLirInstruction *instruction,
    ReaperDabiValue *result
) {
    int64_t integer = 0;
    if (instruction->type_id == (uint32_t)REAPER_HIR_TYPE_I64) {
        if (!parse_i64_text(instruction->text, &integer))
            return REAPER_DABI_RANGE_ERROR;
        *result = reaper_dabi_i64(integer);
        return REAPER_DABI_OK;
    }
    if (instruction->type_id == (uint32_t)REAPER_HIR_TYPE_BOOL) {
        if (strcmp(instruction->text, "true") == 0) {
            *result = reaper_dabi_bool(1);
            return REAPER_DABI_OK;
        }
        if (strcmp(instruction->text, "false") == 0) {
            *result = reaper_dabi_bool(0);
            return REAPER_DABI_OK;
        }
        return REAPER_DABI_INVALID_VALUE;
    }
    if (instruction->type_id == (uint32_t)REAPER_HIR_TYPE_STRING) {
        uint64_t ignored = 0U;
        const uint8_t *bytes = (const uint8_t *)instruction->text;
        while (ignored < instruction->text_length) {
            uint64_t next = 0U;
            if (!utf8_next(bytes, instruction->text_length, ignored, &next))
                return REAPER_DABI_INVALID_VALUE;
            ignored = next;
        }
        return reaper_dabi_string_new(runtime, bytes,
            instruction->text_length, result);
    }
    if (instruction->type_id == (uint32_t)REAPER_HIR_TYPE_UNIT) {
        *result = reaper_dabi_unit();
        return REAPER_DABI_OK;
    }
    return REAPER_DABI_UNSUPPORTED;
}

static ReaperDabiStatus apply_unary(
    const ReaperDabiLirInstruction *instruction,
    const ReaperDabiValue *input,
    ReaperDabiValue *result
) {
    int64_t integer;
    if (strcmp(instruction->text, "+") == 0) {
        if (input->tag != REAPER_DABI_TAG_I64) return REAPER_DABI_TYPE_ERROR;
        *result = reaper_dabi_i64(input->payload.i64);
        return REAPER_DABI_OK;
    }
    if (strcmp(instruction->text, "-") == 0) {
        if (input->tag != REAPER_DABI_TAG_I64) return REAPER_DABI_TYPE_ERROR;
        if (input->payload.i64 == INT64_MIN) return REAPER_DABI_RANGE_ERROR;
        *result = reaper_dabi_i64(-input->payload.i64);
        return REAPER_DABI_OK;
    }
    if (strcmp(instruction->text, "!") == 0 ||
        strcmp(instruction->text, "not") == 0) {
        if (input->tag != REAPER_DABI_TAG_BOOL) return REAPER_DABI_TYPE_ERROR;
        *result = reaper_dabi_bool(input->payload.boolean == 0U);
        return REAPER_DABI_OK;
    }
    (void)integer;
    return REAPER_DABI_UNSUPPORTED;
}

static ReaperDabiStatus value_equal(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *left,
    const ReaperDabiValue *right,
    uint32_t depth,
    int *equal
) {
    if (runtime == NULL || left == NULL || right == NULL || equal == NULL)
        return REAPER_DABI_INVALID_ARGUMENT;
    *equal = 0;
    if (left->tag != right->tag) return REAPER_DABI_OK;
    switch (left->tag) {
    case REAPER_DABI_TAG_UNIT:
        *equal = 1;
        return REAPER_DABI_OK;
    case REAPER_DABI_TAG_I64:
        *equal = left->payload.i64 == right->payload.i64;
        return REAPER_DABI_OK;
    case REAPER_DABI_TAG_BOOL:
    case REAPER_DABI_TAG_FUNCTION:
        *equal = left->payload.boolean == right->payload.boolean;
        return REAPER_DABI_OK;
    case REAPER_DABI_TAG_STRING: {
        int comparison = 0;
        if (!string_compare(left, right, &comparison))
            return REAPER_DABI_INVALID_VALUE;
        *equal = comparison == 0;
        return REAPER_DABI_OK;
    }
    case REAPER_DABI_TAG_ARRAY: {
        uint64_t left_count = 0U;
        uint64_t right_count = 0U;
        ReaperDabiStatus status;
        if (left->payload.object == right->payload.object) {
            *equal = 1;
            return REAPER_DABI_OK;
        }
        if (depth >= REAPER_DABI64_RUNTIME_MAX_DEPTH)
            return REAPER_DABI_RANGE_ERROR;
        status = reaper_dabi_array_length(left, &left_count);
        if (status != REAPER_DABI_OK) return status;
        status = reaper_dabi_array_length(right, &right_count);
        if (status != REAPER_DABI_OK) return status;
        if (left_count != right_count) return REAPER_DABI_OK;
        for (uint64_t i = 0U; i < left_count; ++i) {
            ReaperDabiValue left_item = reaper_dabi_unit();
            ReaperDabiValue right_item = reaper_dabi_unit();
            int items_equal = 0;
            status = reaper_dabi_array_get(runtime, left, i, &left_item);
            if (status == REAPER_DABI_OK)
                status = reaper_dabi_array_get(runtime, right, i, &right_item);
            if (status == REAPER_DABI_OK)
                status = value_equal(runtime, &left_item, &right_item,
                    depth + 1U, &items_equal);
            reaper_dabi_value_drop(runtime, &right_item);
            reaper_dabi_value_drop(runtime, &left_item);
            if (status != REAPER_DABI_OK) return status;
            if (items_equal == 0) return REAPER_DABI_OK;
        }
        *equal = 1;
        return REAPER_DABI_OK;
    }
    case REAPER_DABI_TAG_ITERATOR:
        *equal = left->payload.object == right->payload.object;
        return REAPER_DABI_OK;
    default:
        return REAPER_DABI_INVALID_VALUE;
    }
}

static ReaperDabiStatus apply_binary(
    ReaperDabiRuntime *runtime,
    const ReaperDabiLirInstruction *instruction,
    const ReaperDabiValue *left,
    const ReaperDabiValue *right,
    ReaperDabiValue *result
) {
    const char *op = instruction->text;
    int64_t a;
    int64_t b;
    int64_t value = 0;
    if ((strcmp(op, "+") == 0 || strcmp(op, "++") == 0) &&
        left->tag == REAPER_DABI_TAG_STRING &&
        right->tag == REAPER_DABI_TAG_STRING)
        return reaper_dabi_string_concat(runtime, left, right, result);
    if (strcmp(op, "+") == 0 &&
        left->tag == REAPER_DABI_TAG_ARRAY &&
        right->tag == REAPER_DABI_TAG_ARRAY) {
        uint64_t left_count = 0U;
        uint64_t right_count = 0U;
        ReaperDabiStatus status = reaper_dabi_array_length(left, &left_count);
        if (status != REAPER_DABI_OK) return status;
        status = reaper_dabi_array_length(right, &right_count);
        if (status != REAPER_DABI_OK) return status;
        if (right_count > runtime->max_array_items -
                (left_count > runtime->max_array_items
                    ? runtime->max_array_items : left_count))
            return REAPER_DABI_RANGE_ERROR;
        status = reaper_dabi_array_new(runtime, result);
        if (status != REAPER_DABI_OK) return status;
        for (uint64_t i = 0U; i < left_count + right_count; ++i) {
            ReaperDabiValue item = reaper_dabi_unit();
            status = i < left_count
                ? reaper_dabi_array_get(runtime, left, i, &item)
                : reaper_dabi_array_get(runtime, right, i - left_count, &item);
            if (status == REAPER_DABI_OK)
                status = reaper_dabi_array_push(runtime, result, &item);
            reaper_dabi_value_drop(runtime, &item);
            if (status != REAPER_DABI_OK) {
                reaper_dabi_value_drop(runtime, result);
                return status;
            }
        }
        return REAPER_DABI_OK;
    }
    if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0) {
        int equal = 0;
        ReaperDabiStatus status = value_equal(runtime, left, right, 0U, &equal);
        if (status != REAPER_DABI_OK) return status;
        *result = reaper_dabi_bool(strcmp(op, "==") == 0 ? equal : !equal);
        return REAPER_DABI_OK;
    }

    if (left->tag == REAPER_DABI_TAG_STRING &&
        right->tag == REAPER_DABI_TAG_STRING &&
        (strcmp(op, "<") == 0 || strcmp(op, "<=") == 0 ||
         strcmp(op, ">") == 0 || strcmp(op, ">=") == 0)) {
        int comparison = 0;
        if (!string_compare(left, right, &comparison))
            return REAPER_DABI_INVALID_VALUE;
        if (strcmp(op, "<") == 0) *result = reaper_dabi_bool(comparison < 0);
        else if (strcmp(op, "<=") == 0) *result = reaper_dabi_bool(comparison <= 0);
        else if (strcmp(op, ">") == 0) *result = reaper_dabi_bool(comparison > 0);
        else *result = reaper_dabi_bool(comparison >= 0);
        return REAPER_DABI_OK;
    }

    if (strcmp(op, "++") == 0 &&
        left->tag == REAPER_DABI_TAG_STRING &&
        right->tag == REAPER_DABI_TAG_STRING)
        return reaper_dabi_string_concat(runtime, left, right, result);
    if (left->tag != REAPER_DABI_TAG_I64 ||
        right->tag != REAPER_DABI_TAG_I64) return REAPER_DABI_TYPE_ERROR;
    a = left->payload.i64;
    b = right->payload.i64;
    if (strcmp(op, "+") == 0) {
        if (!add_i64(a, b, &value)) return REAPER_DABI_RANGE_ERROR;
        *result = reaper_dabi_i64(value);
    } else if (strcmp(op, "-") == 0) {
        if (!sub_i64(a, b, &value)) return REAPER_DABI_RANGE_ERROR;
        *result = reaper_dabi_i64(value);
    } else if (strcmp(op, "*") == 0) {
        if (!mul_i64(a, b, &value)) return REAPER_DABI_RANGE_ERROR;
        *result = reaper_dabi_i64(value);
    } else if (strcmp(op, "//") == 0 || strcmp(op, "%") == 0) {
        int64_t quotient;
        int64_t remainder;
        if (b == 0 || (a == INT64_MIN && b == -1))
            return REAPER_DABI_RANGE_ERROR;
        quotient = a / b;
        remainder = a % b;
        if ((strcmp(op, "//") == 0 || strcmp(op, "%") == 0) &&
            remainder != 0 && ((remainder < 0) != (b < 0))) {
            --quotient;
            remainder += b;
        }
        *result = reaper_dabi_i64(strcmp(op, "%") == 0 ? remainder : quotient);
    } else if (strcmp(op, "==") == 0) {
        *result = reaper_dabi_bool(a == b);
    } else if (strcmp(op, "!=") == 0) {
        *result = reaper_dabi_bool(a != b);
    } else if (strcmp(op, "<") == 0) {
        *result = reaper_dabi_bool(a < b);
    } else if (strcmp(op, "<=") == 0) {
        *result = reaper_dabi_bool(a <= b);
    } else if (strcmp(op, ">") == 0) {
        *result = reaper_dabi_bool(a > b);
    } else if (strcmp(op, ">=") == 0) {
        *result = reaper_dabi_bool(a >= b);
    } else {
        return REAPER_DABI_UNSUPPORTED;
    }
    return REAPER_DABI_OK;
}

static ReaperDabiStatus array_copy(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *source,
    ReaperDabiValue *output,
    uint64_t start
) {
    uint64_t count = 0U;
    ReaperDabiStatus status = reaper_dabi_array_length(source, &count);
    if (status != REAPER_DABI_OK) return status;
    if (start > count) return REAPER_DABI_RANGE_ERROR;
    status = reaper_dabi_array_new(runtime, output);
    if (status != REAPER_DABI_OK) return status;
    for (uint64_t i = start; i < count; ++i) {
        ReaperDabiValue value = reaper_dabi_unit();
        status = reaper_dabi_array_get(runtime, source, i, &value);
        if (status == REAPER_DABI_OK)
            status = reaper_dabi_array_push(runtime, output, &value);
        reaper_dabi_value_drop(runtime, &value);
        if (status != REAPER_DABI_OK) {
            reaper_dabi_value_drop(runtime, output);
            return status;
        }
    }
    return REAPER_DABI_OK;
}

static ReaperDabiStatus execute_function(
    ReaperDabiLirExecution *execution,
    uint32_t function_id,
    const ReaperDabiValue *arguments,
    uint64_t argument_count,
    uint32_t depth,
    ReaperDabiValue *result
);

static ReaperDabiStatus execute_callable(
    ReaperDabiLirExecution *execution,
    const ReaperDabiValue *callee,
    const ReaperDabiValue *arguments,
    uint64_t argument_count,
    uint32_t depth,
    uint64_t instruction_index,
    uint32_t function_id,
    ReaperDabiValue *result
);

static ReaperDabiStatus value_truthy(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *value,
    int *truthy
) {
    if (runtime == NULL || value == NULL || truthy == NULL)
        return REAPER_DABI_INVALID_ARGUMENT;
    switch (value->tag) {
    case REAPER_DABI_TAG_UNIT:
        *truthy = 0;
        return REAPER_DABI_OK;
    case REAPER_DABI_TAG_I64:
        *truthy = value->payload.i64 != 0;
        return REAPER_DABI_OK;
    case REAPER_DABI_TAG_BOOL:
        *truthy = value->payload.boolean != 0U;
        return REAPER_DABI_OK;
    case REAPER_DABI_TAG_STRING: {
        const uint8_t *bytes = NULL;
        uint64_t length = 0U;
        ReaperDabiStatus status = reaper_dabi_string_view(value, &bytes, &length);
        (void)bytes;
        if (status == REAPER_DABI_OK) *truthy = length != 0U;
        return status;
    }
    case REAPER_DABI_TAG_ARRAY: {
        uint64_t length = 0U;
        ReaperDabiStatus status = reaper_dabi_array_length(value, &length);
        if (status == REAPER_DABI_OK) *truthy = length != 0U;
        return status;
    }
    case REAPER_DABI_TAG_ITERATOR:
    case REAPER_DABI_TAG_FUNCTION:
        *truthy = 1;
        return REAPER_DABI_OK;
    default:
        return REAPER_DABI_INVALID_VALUE;
    }
}

typedef struct ReaperDabiTextBuffer {
    uint8_t *bytes;
    size_t length;
    size_t capacity;
} ReaperDabiTextBuffer;

static ReaperDabiStatus text_buffer_append(
    ReaperDabiTextBuffer *buffer,
    const uint8_t *bytes,
    size_t length
) {
    size_t required;
    if (buffer == NULL || (length != 0U && bytes == NULL))
        return REAPER_DABI_INVALID_ARGUMENT;
    if (length > (size_t)REAPER_DABI_LIR_MAX_TEXT_BYTES -
            (buffer->length > (size_t)REAPER_DABI_LIR_MAX_TEXT_BYTES
                ? (size_t)REAPER_DABI_LIR_MAX_TEXT_BYTES : buffer->length))
        return REAPER_DABI_RANGE_ERROR;
    if (length > SIZE_MAX - buffer->length - 1U)
        return REAPER_DABI_RANGE_ERROR;
    required = buffer->length + length + 1U;
    if (required > buffer->capacity) {
        size_t next = buffer->capacity == 0U ? 64U : buffer->capacity;
        uint8_t *grown;
        while (next < required) {
            if (next > SIZE_MAX / 2U) {
                next = required;
                break;
            }
            next *= 2U;
        }
        if (next > (size_t)REAPER_DABI_LIR_MAX_TEXT_BYTES + 1U)
            next = (size_t)REAPER_DABI_LIR_MAX_TEXT_BYTES + 1U;
        if (next < required) return REAPER_DABI_RANGE_ERROR;
        grown = realloc(buffer->bytes, next);
        if (grown == NULL) return REAPER_DABI_OUT_OF_MEMORY;
        buffer->bytes = grown;
        buffer->capacity = next;
    }
    if (length != 0U)
        memcpy(buffer->bytes + buffer->length, bytes, length);
    buffer->length += length;
    buffer->bytes[buffer->length] = 0U;
    return REAPER_DABI_OK;
}

static ReaperDabiStatus text_buffer_format_value(
    ReaperDabiRuntime *runtime,
    ReaperDabiTextBuffer *buffer,
    const ReaperDabiValue *value,
    uint32_t depth
) {
    char number[64];
    int count;
    ReaperDabiStatus status;
    if (depth > REAPER_DABI64_RUNTIME_MAX_DEPTH)
        return REAPER_DABI_RANGE_ERROR;
    switch (value->tag) {
    case REAPER_DABI_TAG_UNIT:
        return text_buffer_append(buffer, (const uint8_t *)"nothing", 7U);
    case REAPER_DABI_TAG_I64:
        count = snprintf(number, sizeof number, "%" PRId64, value->payload.i64);
        if (count < 0 || (size_t)count >= sizeof number)
            return REAPER_DABI_RANGE_ERROR;
        return text_buffer_append(buffer, (const uint8_t *)number, (size_t)count);
    case REAPER_DABI_TAG_BOOL:
        return value->payload.boolean != 0U
            ? text_buffer_append(buffer, (const uint8_t *)"true", 4U)
            : text_buffer_append(buffer, (const uint8_t *)"false", 5U);
    case REAPER_DABI_TAG_STRING: {
        const uint8_t *bytes = NULL;
        uint64_t length = 0U;
        status = reaper_dabi_string_view(value, &bytes, &length);
        if (status != REAPER_DABI_OK) return status;
        if (length > SIZE_MAX) return REAPER_DABI_RANGE_ERROR;
        return text_buffer_append(buffer, bytes, (size_t)length);
    }
    case REAPER_DABI_TAG_ARRAY: {
        uint64_t length = 0U;
        status = reaper_dabi_array_length(value, &length);
        if (status != REAPER_DABI_OK) return status;
        status = text_buffer_append(buffer, (const uint8_t *)"[", 1U);
        for (uint64_t i = 0U; status == REAPER_DABI_OK && i < length; ++i) {
            ReaperDabiValue item = reaper_dabi_unit();
            if (i != 0U)
                status = text_buffer_append(buffer, (const uint8_t *)", ", 2U);
            if (status == REAPER_DABI_OK)
                status = reaper_dabi_array_get(runtime, value, i, &item);
            if (status == REAPER_DABI_OK)
                status = text_buffer_format_value(runtime, buffer, &item, depth + 1U);
            reaper_dabi_value_drop(runtime, &item);
        }
        if (status == REAPER_DABI_OK)
            status = text_buffer_append(buffer, (const uint8_t *)"]", 1U);
        return status;
    }
    default:
        return REAPER_DABI_UNSUPPORTED;
    }
}

static ReaperDabiStatus value_to_text(
    ReaperDabiRuntime *runtime,
    const ReaperDabiValue *value,
    ReaperDabiValue *result
) {
    ReaperDabiTextBuffer buffer = {NULL, 0U, 0U};
    ReaperDabiStatus status =
        text_buffer_format_value(runtime, &buffer, value, 0U);
    if (status == REAPER_DABI_OK) {
        status = reaper_dabi_string_new(runtime, buffer.bytes,
            (uint64_t)buffer.length, result);
    }
    free(buffer.bytes);
    return status;
}

static ReaperDabiStatus builtin_call(
    ReaperDabiLirExecution *execution,
    uint32_t builtin_id,
    const ReaperDabiValue *arguments,
    uint64_t argument_count,
    uint32_t depth,
    uint64_t instruction_index,
    uint32_t function_id,
    ReaperDabiValue *result
) {
    ReaperDabiRuntime *runtime = execution->runtime;
    ReaperDabiStatus status = REAPER_DABI_OK;
    if (result == NULL || (argument_count != 0U && arguments == NULL))
        return REAPER_DABI_INVALID_ARGUMENT;
    *result = reaper_dabi_unit();

    switch (builtin_id) {
    case REAPER_DABI_LIR_BUILTIN_RANGE: {
        int64_t start = 0;
        int64_t stop = 0;
        int64_t step = 1;
        if (argument_count < 1U || argument_count > 3U)
            return REAPER_DABI_ARITY_ERROR;
        for (uint64_t i = 0U; i < argument_count; ++i) {
            if (arguments[i].tag != REAPER_DABI_TAG_I64)
                return REAPER_DABI_TYPE_ERROR;
        }
        if (argument_count == 1U) {
            stop = arguments[0].payload.i64;
        } else {
            start = arguments[0].payload.i64;
            stop = arguments[1].payload.i64;
            if (argument_count == 3U) step = arguments[2].payload.i64;
        }
        if (step == 0) return REAPER_DABI_RANGE_ERROR;
        status = reaper_dabi_array_new(runtime, result);
        if (status != REAPER_DABI_OK) return status;
        int64_t current = start;
        while ((step > 0 && current < stop) ||
               (step < 0 && current > stop)) {
            ReaperDabiValue item = reaper_dabi_i64(current);
            status = reaper_dabi_array_push(runtime, result, &item);
            if (status != REAPER_DABI_OK) break;
            if (step > 0 && current > INT64_MAX - step)
                break;
            if (step < 0 && current < INT64_MIN - step)
                break;
            current += step;
        }
        if (status != REAPER_DABI_OK) reaper_dabi_value_drop(runtime, result);
        return status;
    }
    case REAPER_DABI_LIR_BUILTIN_SIZE:
    case REAPER_DABI_LIR_BUILTIN_LEN: {
        uint64_t count = 0U;
        if (argument_count != 1U) return REAPER_DABI_ARITY_ERROR;
        if (arguments[0].tag == REAPER_DABI_TAG_ARRAY) {
            status = reaper_dabi_array_length(&arguments[0], &count);
        } else if (arguments[0].tag == REAPER_DABI_TAG_STRING) {
            status = string_codepoint_length(&arguments[0], &count);
        } else {
            return REAPER_DABI_TYPE_ERROR;
        }
        if (status != REAPER_DABI_OK) return status;
        if (count > (uint64_t)INT64_MAX) return REAPER_DABI_RANGE_ERROR;
        *result = reaper_dabi_i64((int64_t)count);
        return REAPER_DABI_OK;
    }
    case REAPER_DABI_LIR_BUILTIN_TEXT:
    case REAPER_DABI_LIR_BUILTIN_TO_STR: {
        char buffer[64];
        int length = 0;
        const uint8_t *bytes = NULL;
        uint64_t byte_length = 0U;
        if (argument_count != 1U) return REAPER_DABI_ARITY_ERROR;
        if (arguments[0].tag == REAPER_DABI_TAG_STRING)
            return reaper_dabi_value_copy(runtime, &arguments[0], result);
        if (arguments[0].tag == REAPER_DABI_TAG_ARRAY)
            return value_to_text(runtime, &arguments[0], result);
        if (arguments[0].tag == REAPER_DABI_TAG_I64) {
            length = snprintf(buffer, sizeof buffer, "%" PRId64,
                              arguments[0].payload.i64);
        } else if (arguments[0].tag == REAPER_DABI_TAG_BOOL) {
            const char *literal = arguments[0].payload.boolean != 0U
                ? "true" : "false";
            length = (int)strlen(literal);
            memcpy(buffer, literal, (size_t)length);
        } else if (arguments[0].tag == REAPER_DABI_TAG_UNIT) {
            memcpy(buffer, "nothing", 7U);
            length = 7;
        } else {
            return REAPER_DABI_UNSUPPORTED;
        }
        if (length < 0 || (size_t)length >= sizeof buffer)
            return REAPER_DABI_RANGE_ERROR;
        bytes = (const uint8_t *)buffer;
        byte_length = (uint64_t)length;
        return reaper_dabi_string_new(runtime, bytes, byte_length, result);
    }
    case REAPER_DABI_LIR_BUILTIN_PUSH: {
        if (argument_count != 2U ||
            arguments[0].tag != REAPER_DABI_TAG_ARRAY)
            return REAPER_DABI_TYPE_ERROR;
        status = array_copy(runtime, &arguments[0], result, 0U);
        if (status == REAPER_DABI_OK)
            status = reaper_dabi_array_push(runtime, result, &arguments[1]);
        if (status != REAPER_DABI_OK) reaper_dabi_value_drop(runtime, result);
        return status;
    }
    case REAPER_DABI_LIR_BUILTIN_CONCAT: {
        int strings = 1;
        int arrays = 1;
        if (argument_count == 0U) {
            static const uint8_t empty[] = "";
            return reaper_dabi_string_new(runtime, empty, 0U, result);
        }
        for (uint64_t i = 0U; i < argument_count; ++i) {
            strings = strings && arguments[i].tag == REAPER_DABI_TAG_STRING;
            arrays = arrays && arguments[i].tag == REAPER_DABI_TAG_ARRAY;
        }
        if (!strings && !arrays) return REAPER_DABI_TYPE_ERROR;
        if (strings) {
            status = reaper_dabi_value_copy(runtime, &arguments[0], result);
            for (uint64_t i = 1U; status == REAPER_DABI_OK && i < argument_count; ++i) {
                ReaperDabiValue joined = reaper_dabi_unit();
                status = reaper_dabi_string_concat(runtime, result,
                    &arguments[i], &joined);
                reaper_dabi_value_drop(runtime, result);
                if (status == REAPER_DABI_OK) *result = joined;
            }
            if (status != REAPER_DABI_OK) reaper_dabi_value_drop(runtime, result);
            return status;
        }
        status = reaper_dabi_array_new(runtime, result);
        if (status != REAPER_DABI_OK) return status;
        for (uint64_t i = 0U; i < argument_count && status == REAPER_DABI_OK; ++i) {
            uint64_t count = 0U;
            status = reaper_dabi_array_length(&arguments[i], &count);
            for (uint64_t j = 0U; j < count && status == REAPER_DABI_OK; ++j) {
                ReaperDabiValue item = reaper_dabi_unit();
                status = reaper_dabi_array_get(runtime, &arguments[i], j, &item);
                if (status == REAPER_DABI_OK)
                    status = reaper_dabi_array_push(runtime, result, &item);
                reaper_dabi_value_drop(runtime, &item);
            }
        }
        if (status != REAPER_DABI_OK) reaper_dabi_value_drop(runtime, result);
        return status;
    }
    case REAPER_DABI_LIR_BUILTIN_EXTEND: {
        if (argument_count != 2U ||
            arguments[0].tag != REAPER_DABI_TAG_ARRAY ||
            arguments[1].tag != REAPER_DABI_TAG_ARRAY)
            return REAPER_DABI_TYPE_ERROR;
        ReaperDabiValue args[2] = {arguments[0], arguments[1]};
        return builtin_call(execution, REAPER_DABI_LIR_BUILTIN_CONCAT,
            args, 2U, depth, instruction_index, function_id, result);
    }
    case REAPER_DABI_LIR_BUILTIN_FIRST: {
        if (argument_count != 1U ||
            arguments[0].tag != REAPER_DABI_TAG_ARRAY)
            return REAPER_DABI_TYPE_ERROR;
        return reaper_dabi_array_get(runtime, &arguments[0], 0U, result);
    }
    case REAPER_DABI_LIR_BUILTIN_REST: {
        uint64_t count = 0U;
        if (argument_count != 1U ||
            arguments[0].tag != REAPER_DABI_TAG_ARRAY)
            return REAPER_DABI_TYPE_ERROR;
        status = reaper_dabi_array_length(&arguments[0], &count);
        if (status != REAPER_DABI_OK) return status;
        return array_copy(runtime, &arguments[0], result,
            count == 0U ? 0U : 1U);
    }
    case REAPER_DABI_LIR_BUILTIN_SUM: {
        uint64_t count = 0U;
        int64_t total = 0;
        if (argument_count != 1U ||
            arguments[0].tag != REAPER_DABI_TAG_ARRAY)
            return REAPER_DABI_TYPE_ERROR;
        status = reaper_dabi_array_length(&arguments[0], &count);
        for (uint64_t i = 0U; status == REAPER_DABI_OK && i < count; ++i) {
            ReaperDabiValue item = reaper_dabi_unit();
            status = reaper_dabi_array_get(runtime, &arguments[0], i, &item);
            if (status == REAPER_DABI_OK) {
                if (item.tag != REAPER_DABI_TAG_I64 ||
                    !add_i64(total, item.payload.i64, &total))
                    status = item.tag != REAPER_DABI_TAG_I64
                        ? REAPER_DABI_TYPE_ERROR : REAPER_DABI_RANGE_ERROR;
            }
            reaper_dabi_value_drop(runtime, &item);
        }
        if (status == REAPER_DABI_OK) *result = reaper_dabi_i64(total);
        return status;
    }
    case REAPER_DABI_LIR_BUILTIN_MAP:
    case REAPER_DABI_LIR_BUILTIN_KEEP:
    case REAPER_DABI_LIR_BUILTIN_FILTER: {
        uint64_t count = 0U;
        if (argument_count != 2U ||
            arguments[0].tag != REAPER_DABI_TAG_ARRAY ||
            arguments[1].tag != REAPER_DABI_TAG_FUNCTION)
            return REAPER_DABI_TYPE_ERROR;
        status = reaper_dabi_array_length(&arguments[0], &count);
        if (status != REAPER_DABI_OK) return status;
        status = reaper_dabi_array_new(runtime, result);
        for (uint64_t i = 0U; i < count && status == REAPER_DABI_OK; ++i) {
            ReaperDabiValue item = reaper_dabi_unit();
            ReaperDabiValue callback_result = reaper_dabi_unit();
            status = reaper_dabi_array_get(runtime, &arguments[0], i, &item);
            if (status == REAPER_DABI_OK)
                status = execute_callable(execution, &arguments[1],
                    &item, 1U, depth + 1U, instruction_index, function_id,
                    &callback_result);
            if (status == REAPER_DABI_OK) {
                if (builtin_id == REAPER_DABI_LIR_BUILTIN_MAP) {
                    status = reaper_dabi_array_push(runtime, result, &callback_result);
                } else {
                    int keep_item = 0;
                    status = value_truthy(runtime, &callback_result, &keep_item);
                    if (status == REAPER_DABI_OK && keep_item != 0)
                        status = reaper_dabi_array_push(runtime, result, &item);
                }
            }
            reaper_dabi_value_drop(runtime, &callback_result);
            reaper_dabi_value_drop(runtime, &item);
        }
        if (status != REAPER_DABI_OK) reaper_dabi_value_drop(runtime, result);
        return status;
    }
    case REAPER_DABI_LIR_BUILTIN_FOLD:
    case REAPER_DABI_LIR_BUILTIN_REDUCE: {
        uint64_t count = 0U;
        ReaperDabiValue accumulator = reaper_dabi_unit();
        if (argument_count != 3U ||
            arguments[0].tag != REAPER_DABI_TAG_ARRAY ||
            arguments[2].tag != REAPER_DABI_TAG_FUNCTION)
            return REAPER_DABI_TYPE_ERROR;
        status = reaper_dabi_array_length(&arguments[0], &count);
        if (status != REAPER_DABI_OK) return status;
        status = reaper_dabi_value_copy(runtime, &arguments[1], &accumulator);
        for (uint64_t i = 0U; i < count && status == REAPER_DABI_OK; ++i) {
            ReaperDabiValue item = reaper_dabi_unit();
            ReaperDabiValue call_args[2] = {
                reaper_dabi_unit(), reaper_dabi_unit()
            };
            ReaperDabiValue next = reaper_dabi_unit();
            status = reaper_dabi_array_get(runtime, &arguments[0], i, &item);
            if (status == REAPER_DABI_OK)
                status = reaper_dabi_value_copy(runtime, &accumulator, &call_args[0]);
            if (status == REAPER_DABI_OK)
                status = reaper_dabi_value_copy(runtime, &item, &call_args[1]);
            if (status == REAPER_DABI_OK)
                status = execute_callable(execution, &arguments[2], call_args,
                    2U, depth + 1U, instruction_index, function_id, &next);
            reaper_dabi_value_drop(runtime, &call_args[0]);
            reaper_dabi_value_drop(runtime, &call_args[1]);
            reaper_dabi_value_drop(runtime, &item);
            if (status == REAPER_DABI_OK) {
                reaper_dabi_value_drop(runtime, &accumulator);
                accumulator = next;
            } else {
                reaper_dabi_value_drop(runtime, &next);
            }
        }
        if (status == REAPER_DABI_OK) *result = accumulator;
        else reaper_dabi_value_drop(runtime, &accumulator);
        return status;
    }
    default:
        return REAPER_DABI_UNSUPPORTED;
    }
}

static ReaperDabiStatus execute_callable(
    ReaperDabiLirExecution *execution,
    const ReaperDabiValue *callee,
    const ReaperDabiValue *arguments,
    uint64_t argument_count,
    uint32_t depth,
    uint64_t instruction_index,
    uint32_t function_id,
    ReaperDabiValue *result
) {
    uint64_t identity;
    if (callee == NULL || callee->tag != REAPER_DABI_TAG_FUNCTION)
        return REAPER_DABI_TYPE_ERROR;
    identity = callee->payload.boolean;
    if ((identity & REAPER_DABI_LIR_BUILTIN_FLAG) != 0U) {
        uint64_t builtin = identity & ~REAPER_DABI_LIR_BUILTIN_FLAG;
        if (builtin > UINT32_MAX) return REAPER_DABI_INVALID_VALUE;
        return builtin_call(execution, (uint32_t)builtin, arguments,
            argument_count, depth, instruction_index, function_id, result);
    }
    if (identity >= execution->program->function_count)
        return REAPER_DABI_INVALID_VALUE;
    return execute_function(execution, (uint32_t)identity, arguments,
        argument_count, depth, result);
}

static ReaperDabiStatus execute_function(
    ReaperDabiLirExecution *execution,
    uint32_t function_id,
    const ReaperDabiValue *arguments,
    uint64_t argument_count,
    uint32_t depth,
    ReaperDabiValue *result
) {
    const ReaperDabiLirProgram *program = execution->program;
    ReaperDabiRuntime *runtime = execution->runtime;
    const ReaperDabiLirFunction *function;
    ReaperDabiFrame frame;
    ReaperDabiStatus status;
    uint64_t slot_count;
    uint64_t pc;
    uint64_t end_pc;
    int returned = 0;

    if (result == NULL) return REAPER_DABI_INVALID_ARGUMENT;
    *result = reaper_dabi_unit();
    if (depth >= program->call_depth_limit)
        return lir_fail(execution->error, 0U, function_id,
            REAPER_DABI_RANGE_ERROR, "DABI64 function call-depth limit exceeded");
    if (function_id >= program->function_count)
        return lir_fail(execution->error, 0U, function_id,
            REAPER_DABI_INVALID_ARGUMENT, "DABI64 call references an unknown function");
    function = &program->functions[function_id];
    if (argument_count != function->parameter_count ||
        (argument_count != 0U && arguments == NULL))
        return lir_fail(execution->error, 0U, function_id,
            REAPER_DABI_ARITY_ERROR, "DABI64 function argument count does not match its signature");
    if (function->vreg_count > UINT64_MAX - function->local_count)
        return lir_fail(execution->error, 0U, function_id,
            REAPER_DABI_RANGE_ERROR, "DABI64 frame slot count overflows");
    slot_count = function->vreg_count + function->local_count;
    if (slot_count > runtime->max_frame_slots)
        return lir_fail(execution->error, 0U, function_id,
            REAPER_DABI_RANGE_ERROR, "DABI64 function frame exceeds runtime slot limits");

    status = reaper_dabi_frame_init(&frame, runtime);
    if (status != REAPER_DABI_OK)
        return lir_fail(execution->error, 0U, function_id, status,
            "cannot initialize DABI64 function frame");
    for (uint64_t i = 0U; i < slot_count; ++i) {
        uint64_t slot = REAPER_DABI64_NO_SLOT;
        ReaperDabiValue unit = reaper_dabi_unit();
        status = reaper_dabi_frame_hold(&frame, &unit, &slot);
        if (status != REAPER_DABI_OK) {
            status = lir_fail(execution->error, 0U, function_id, status,
                "cannot allocate DABI64 function frame slots");
            goto cleanup;
        }
    }
    for (uint64_t i = 0U; i < argument_count; ++i) {
        uint64_t parameter_slot = program->parameter_slots[
            function->parameter_offset + i];
        if (parameter_slot >= function->local_count) {
            status = lir_fail(execution->error, 0U, function_id,
                REAPER_DABI_INVALID_ARGUMENT, "DABI64 parameter slot is outside its local frame");
            goto cleanup;
        }
        status = reaper_dabi_frame_set(&frame,
            function->vreg_count + parameter_slot, &arguments[i]);
        if (status != REAPER_DABI_OK) {
            status = lir_fail(execution->error, 0U, function_id, status,
                "cannot bind DABI64 function argument");
            goto cleanup;
        }
    }

    pc = function->entry_pc;
    end_pc = function->first_pc + function->instruction_count;
    while (pc < end_pc) {
        const ReaperDabiLirInstruction *instruction =
            &program->instructions[pc];
        ReaperDabiValue temporary = reaper_dabi_unit();
        if (execution->steps >= program->step_limit) {
            status = lir_fail(execution->error, pc, function_id,
                REAPER_DABI_RANGE_ERROR, "DABI64 module instruction budget exceeded");
            goto cleanup;
        }
        ++execution->steps;
        switch (instruction->opcode) {
        case REAPER_DABI_LIR_CONST:
            status = constant_value(runtime, instruction, &temporary);
            if (status == REAPER_DABI_OK)
                status = reaper_dabi_frame_set(&frame, instruction->destination,
                                               &temporary);
            reaper_dabi_value_drop(runtime, &temporary);
            if (status != REAPER_DABI_OK) goto instruction_error;
            ++pc;
            break;
        case REAPER_DABI_LIR_FUNCTION_REF:
            temporary = reaper_dabi_function(instruction->function_id);
            status = reaper_dabi_frame_set(&frame, instruction->destination,
                                           &temporary);
            if (status != REAPER_DABI_OK) goto instruction_error;
            ++pc;
            break;
        case REAPER_DABI_LIR_BUILTIN_REF:
            temporary = reaper_dabi_function(
                REAPER_DABI_LIR_BUILTIN_FLAG | instruction->builtin_id);
            status = reaper_dabi_frame_set(&frame, instruction->destination,
                                           &temporary);
            if (status != REAPER_DABI_OK) goto instruction_error;
            ++pc;
            break;
        case REAPER_DABI_LIR_LOAD_SLOT:
            if (instruction->slot_id >= function->local_count) {
                status = REAPER_DABI_RANGE_ERROR;
                goto instruction_error;
            }
            status = reaper_dabi_frame_set(&frame, instruction->destination,
                &frame.values[function->vreg_count + instruction->slot_id]);
            if (status != REAPER_DABI_OK) goto instruction_error;
            ++pc;
            break;
        case REAPER_DABI_LIR_STORE_SLOT:
            if (instruction->slot_id >= function->local_count ||
                instruction->left >= function->vreg_count) {
                status = REAPER_DABI_RANGE_ERROR;
                goto instruction_error;
            }
            status = reaper_dabi_frame_set(&frame,
                function->vreg_count + instruction->slot_id,
                &frame.values[instruction->left]);
            if (status != REAPER_DABI_OK) goto instruction_error;
            ++pc;
            break;
        case REAPER_DABI_LIR_UNARY:
            if (instruction->left >= function->vreg_count) {
                status = REAPER_DABI_RANGE_ERROR;
                goto instruction_error;
            }
            status = apply_unary(instruction, &frame.values[instruction->left],
                                 &temporary);
            if (status == REAPER_DABI_OK)
                status = reaper_dabi_frame_set(&frame, instruction->destination,
                                               &temporary);
            reaper_dabi_value_drop(runtime, &temporary);
            if (status != REAPER_DABI_OK) goto instruction_error;
            ++pc;
            break;
        case REAPER_DABI_LIR_BINARY:
            if (instruction->left >= function->vreg_count ||
                instruction->right >= function->vreg_count) {
                status = REAPER_DABI_RANGE_ERROR;
                goto instruction_error;
            }
            status = apply_binary(runtime, instruction,
                &frame.values[instruction->left],
                &frame.values[instruction->right], &temporary);
            if (status == REAPER_DABI_OK)
                status = reaper_dabi_frame_set(&frame, instruction->destination,
                                               &temporary);
            reaper_dabi_value_drop(runtime, &temporary);
            if (status != REAPER_DABI_OK) goto instruction_error;
            ++pc;
            break;
        case REAPER_DABI_LIR_LIST:
            status = reaper_dabi_array_new(runtime, &temporary);
            for (uint64_t i = 0U; status == REAPER_DABI_OK &&
                 i < instruction->operand_count; ++i) {
                uint64_t operand = program->operands[
                    instruction->operand_offset + i];
                if (operand >= function->vreg_count) {
                    status = REAPER_DABI_RANGE_ERROR;
                    break;
                }
                status = reaper_dabi_array_push(runtime, &temporary,
                    &frame.values[operand]);
            }
            if (status == REAPER_DABI_OK)
                status = reaper_dabi_frame_set(&frame, instruction->destination,
                                               &temporary);
            reaper_dabi_value_drop(runtime, &temporary);
            if (status != REAPER_DABI_OK) goto instruction_error;
            ++pc;
            break;
        case REAPER_DABI_LIR_INDEX:
            if (instruction->left >= function->vreg_count ||
                instruction->right >= function->vreg_count) {
                status = REAPER_DABI_RANGE_ERROR;
                goto instruction_error;
            }
            if (frame.values[instruction->right].tag != REAPER_DABI_TAG_I64) {
                status = REAPER_DABI_TYPE_ERROR;
                goto instruction_error;
            }
            if (frame.values[instruction->left].tag == REAPER_DABI_TAG_ARRAY) {
                int64_t index = frame.values[instruction->right].payload.i64;
                uint64_t length = 0U;
                status = reaper_dabi_array_length(
                    &frame.values[instruction->left], &length);
                if (status != REAPER_DABI_OK) goto instruction_error;
                if (index < 0) {
                    uint64_t magnitude = (uint64_t)(-(index + 1)) + 1U;
                    if (magnitude > length) {
                        status = REAPER_DABI_RANGE_ERROR;
                        goto instruction_error;
                    }
                    index = (int64_t)(length - magnitude);
                }
                status = reaper_dabi_array_get(runtime,
                    &frame.values[instruction->left], (uint64_t)index,
                    &temporary);
            } else if (frame.values[instruction->left].tag == REAPER_DABI_TAG_STRING) {
                status = string_index(runtime,
                    &frame.values[instruction->left],
                    frame.values[instruction->right].payload.i64, &temporary);
            } else {
                status = REAPER_DABI_TYPE_ERROR;
            }
            if (status == REAPER_DABI_OK)
                status = reaper_dabi_frame_set(&frame, instruction->destination,
                                               &temporary);
            reaper_dabi_value_drop(runtime, &temporary);
            if (status != REAPER_DABI_OK) goto instruction_error;
            ++pc;
            break;
        case REAPER_DABI_LIR_CALL: {
            ReaperDabiValue arguments[REAPER_DABI_LIR_MAX_ARGUMENTS];
            ReaperDabiValue call_result = reaper_dabi_unit();
            ReaperDabiValue callee = reaper_dabi_unit();
            memset(arguments, 0, sizeof arguments);
            for (size_t i = 0U; i < REAPER_DABI_LIR_MAX_ARGUMENTS; ++i)
                arguments[i] = reaper_dabi_unit();
            if (instruction->left >= function->vreg_count ||
                instruction->operand_count > REAPER_DABI_LIR_MAX_ARGUMENTS) {
                status = REAPER_DABI_RANGE_ERROR;
                goto call_cleanup;
            }
            status = reaper_dabi_value_copy(runtime,
                &frame.values[instruction->left], &callee);
            for (uint64_t i = 0U; status == REAPER_DABI_OK &&
                 i < instruction->operand_count; ++i) {
                uint64_t operand = program->operands[
                    instruction->operand_offset + i];
                if (operand >= function->vreg_count) {
                    status = REAPER_DABI_RANGE_ERROR;
                    break;
                }
                status = reaper_dabi_value_copy(runtime,
                    &frame.values[operand], &arguments[i]);
            }
            if (status == REAPER_DABI_OK)
                status = execute_callable(execution, &callee, arguments,
                    instruction->operand_count, depth + 1U, pc, function_id,
                    &call_result);
            if (status == REAPER_DABI_OK &&
                instruction->destination != REAPER_DABI_LIR_NO_SLOT)
                status = reaper_dabi_frame_set(&frame,
                    instruction->destination, &call_result);
call_cleanup:
            for (size_t i = 0U; i < REAPER_DABI_LIR_MAX_ARGUMENTS; ++i)
                reaper_dabi_value_drop(runtime, &arguments[i]);
            reaper_dabi_value_drop(runtime, &callee);
            reaper_dabi_value_drop(runtime, &call_result);
            if (status != REAPER_DABI_OK) goto instruction_error;
            ++pc;
            break;
        }
        case REAPER_DABI_LIR_EMIT:
            if (instruction->left >= function->vreg_count) {
                status = REAPER_DABI_RANGE_ERROR;
                goto instruction_error;
            }
            status = reaper_dabi_emit(runtime, &frame.values[instruction->left]);
            if (status != REAPER_DABI_OK) goto instruction_error;
            ++pc;
            break;
        case REAPER_DABI_LIR_DROP:
            if (instruction->left >= function->vreg_count) {
                status = REAPER_DABI_RANGE_ERROR;
                goto instruction_error;
            }
            reaper_dabi_value_drop(runtime, &frame.values[instruction->left]);
            ++pc;
            break;
        case REAPER_DABI_LIR_ITER_INIT:
            if (instruction->left >= function->vreg_count) {
                status = REAPER_DABI_RANGE_ERROR;
                goto instruction_error;
            }
            status = reaper_dabi_iterator_begin(runtime,
                &frame.values[instruction->left], &temporary);
            if (status == REAPER_DABI_OK)
                status = reaper_dabi_frame_set(&frame, instruction->destination,
                                               &temporary);
            reaper_dabi_value_drop(runtime, &temporary);
            if (status != REAPER_DABI_OK) goto instruction_error;
            ++pc;
            break;
        case REAPER_DABI_LIR_ITER_NEXT: {
            int has_value = 0;
            ReaperDabiValue current = reaper_dabi_unit();
            if (instruction->left >= function->vreg_count) {
                status = REAPER_DABI_RANGE_ERROR;
                goto instruction_error;
            }
            status = reaper_dabi_iterator_next(runtime,
                &frame.values[instruction->left], &current, &has_value);
            reaper_dabi_value_drop(runtime, &current);
            if (status == REAPER_DABI_OK) {
                temporary = reaper_dabi_bool(has_value);
                status = reaper_dabi_frame_set(&frame,
                    instruction->destination, &temporary);
            }
            if (status != REAPER_DABI_OK) goto instruction_error;
            ++pc;
            break;
        }
        case REAPER_DABI_LIR_ITER_CURRENT:
            if (instruction->left >= function->vreg_count) {
                status = REAPER_DABI_RANGE_ERROR;
                goto instruction_error;
            }
            status = reaper_dabi_iterator_current(runtime,
                &frame.values[instruction->left], &temporary);
            if (status == REAPER_DABI_OK)
                status = reaper_dabi_frame_set(&frame, instruction->destination,
                                               &temporary);
            reaper_dabi_value_drop(runtime, &temporary);
            if (status != REAPER_DABI_OK) goto instruction_error;
            ++pc;
            break;
        case REAPER_DABI_LIR_JUMP:
            pc = instruction->target_true;
            break;
        case REAPER_DABI_LIR_BRANCH: {
            if (instruction->left >= function->vreg_count) {
                status = REAPER_DABI_RANGE_ERROR;
                goto instruction_error;
            }
            const ReaperDabiValue *condition = &frame.values[instruction->left];
            if (condition->tag != REAPER_DABI_TAG_BOOL) {
                status = REAPER_DABI_TYPE_ERROR;
                goto instruction_error;
            }
            pc = condition->payload.boolean != 0U
                ? instruction->target_true : instruction->target_false;
            break;
        }
        case REAPER_DABI_LIR_RETURN:
            if (instruction->left == REAPER_LIR_NO_VALUE) {
                *result = reaper_dabi_unit();
            } else {
                if (instruction->left >= function->vreg_count) {
                    status = REAPER_DABI_RANGE_ERROR;
                    goto instruction_error;
                }
                status = reaper_dabi_value_copy(runtime,
                    &frame.values[instruction->left], result);
                if (status != REAPER_DABI_OK) goto instruction_error;
            }
            returned = 1;
            pc = end_pc;
            break;
        default:
            status = REAPER_DABI_UNSUPPORTED;
            goto instruction_error;
        }
        continue;

instruction_error:
        status = lir_fail(execution->error, pc, function_id, status,
                          reaper_dabi_status_name(status));
        goto cleanup;
    }

    if (!returned)
        status = lir_fail(execution->error, pc, function_id,
            REAPER_DABI_INVALID_ARGUMENT,
            "DABI64 function reached the end without RETURN");
    else
        status = REAPER_DABI_OK;

cleanup:
    reaper_dabi_frame_destroy(&frame);
    if (status != REAPER_DABI_OK) reaper_dabi_value_drop(runtime, result);
    return status;
}

static int builtin_arity(
    uint32_t builtin_id,
    uint64_t *minimum,
    uint64_t *maximum
) {
    if (minimum == NULL || maximum == NULL) return 0;
    switch (builtin_id) {
    case REAPER_DABI_LIR_BUILTIN_RANGE:
        *minimum = 1U; *maximum = 3U; return 1;
    case REAPER_DABI_LIR_BUILTIN_SIZE:
    case REAPER_DABI_LIR_BUILTIN_LEN:
    case REAPER_DABI_LIR_BUILTIN_TEXT:
    case REAPER_DABI_LIR_BUILTIN_TO_STR:
    case REAPER_DABI_LIR_BUILTIN_FIRST:
    case REAPER_DABI_LIR_BUILTIN_REST:
    case REAPER_DABI_LIR_BUILTIN_SUM:
        *minimum = 1U; *maximum = 1U; return 1;
    case REAPER_DABI_LIR_BUILTIN_PUSH:
    case REAPER_DABI_LIR_BUILTIN_EXTEND:
    case REAPER_DABI_LIR_BUILTIN_MAP:
    case REAPER_DABI_LIR_BUILTIN_KEEP:
    case REAPER_DABI_LIR_BUILTIN_FILTER:
        *minimum = 2U; *maximum = 2U; return 1;
    case REAPER_DABI_LIR_BUILTIN_CONCAT:
        *minimum = 0U; *maximum = REAPER_DABI_LIR_MAX_ARGUMENTS; return 1;
    case REAPER_DABI_LIR_BUILTIN_FOLD:
    case REAPER_DABI_LIR_BUILTIN_REDUCE:
        *minimum = 3U; *maximum = 3U; return 1;
    default:
        return 0;
    }
}

ReaperDabiStatus reaper_dabi_lir_program_verify(
    const ReaperDabiLirProgram *program,
    ReaperDabiLirError *error
) {
    if (error != NULL) {
        error->instruction_index = 0U;
        error->function_id = 0U;
        error->status = REAPER_DABI_OK;
        error->message[0] = '\0';
    }
    if (program == NULL || program->version != REAPER_DABI_LIR_VERSION ||
        program->instructions == NULL || program->functions == NULL ||
        program->function_count == 0U ||
        program->entry_function >= program->function_count ||
        program->instruction_count == 0U ||
        program->step_limit == 0U || program->call_depth_limit == 0U ||
        program->call_depth_limit > REAPER_DABI64_RUNTIME_MAX_DEPTH ||
        (program->operand_count != 0U && program->operands == NULL) ||
        (program->parameter_count != 0U && program->parameter_slots == NULL))
        return lir_fail(error, 0U, 0U, REAPER_DABI_INVALID_ARGUMENT,
                        "DABI64 LIR module metadata is incomplete or incompatible");
    if (program->instruction_count > REAPER_DABI_LIR_MAX_INSTRUCTIONS ||
        program->function_count > REAPER_DABI_LIR_MAX_FUNCTIONS)
        return lir_fail(error, 0U, 0U, REAPER_DABI_RANGE_ERROR,
                        "DABI64 LIR module exceeds configured limits");

    if (program->functions[program->entry_function].name == NULL ||
        strcmp(program->functions[program->entry_function].name, "dak_main") != 0)
        return lir_fail(error, 0U, program->entry_function,
            REAPER_DABI_INVALID_ARGUMENT, "DABI64 entry function must be dak_main");

    uint64_t expected_first = 0U;
    for (uint64_t f = 0U; f < program->function_count; ++f) {
        const ReaperDabiLirFunction *function = &program->functions[f];
        if (function->name == NULL ||
            function->first_pc != expected_first ||
            function->instruction_count == 0U ||
            function->first_pc > program->instruction_count ||
            function->instruction_count >
                program->instruction_count - function->first_pc ||
            function->entry_pc < function->first_pc ||
            function->entry_pc - function->first_pc >= function->instruction_count ||
            function->vreg_count > REAPER_DABI_LIR_MAX_SLOTS ||
            function->local_count > REAPER_DABI_LIR_MAX_SLOTS ||
            function->vreg_count > UINT64_MAX - function->local_count ||
            function->vreg_count + function->local_count >
                REAPER_DABI_LIR_MAX_SLOTS ||
            (function->parameter_count != 0U &&
             (function->parameter_offset > program->parameter_count ||
              function->parameter_count >
                program->parameter_count - function->parameter_offset)))
            return lir_fail(error, function->first_pc, (uint32_t)f,
                REAPER_DABI_RANGE_ERROR, "DABI64 function metadata or frame layout is invalid");
        for (uint64_t p = 0U; p < function->parameter_count; ++p) {
            uint64_t slot = program->parameter_slots[function->parameter_offset + p];
            if (slot >= function->local_count)
                return lir_fail(error, function->first_pc, (uint32_t)f,
                    REAPER_DABI_RANGE_ERROR, "DABI64 parameter slot is outside its local frame");
        }
        expected_first += function->instruction_count;
    }
    if (expected_first != program->instruction_count)
        return lir_fail(error, expected_first, 0U, REAPER_DABI_INVALID_ARGUMENT,
                        "DABI64 function ranges do not cover the instruction stream");

    for (uint64_t f = 0U; f < program->function_count; ++f) {
        const ReaperDabiLirFunction *function = &program->functions[f];
        uint64_t end = function->first_pc + function->instruction_count;
        for (uint64_t pc = function->first_pc; pc < end; ++pc) {
            const ReaperDabiLirInstruction *instruction =
                &program->instructions[pc];
            int has_destination =
                instruction->opcode != REAPER_DABI_LIR_STORE_SLOT &&
                instruction->opcode != REAPER_DABI_LIR_EMIT &&
                instruction->opcode != REAPER_DABI_LIR_DROP &&
                instruction->opcode != REAPER_DABI_LIR_JUMP &&
                instruction->opcode != REAPER_DABI_LIR_BRANCH &&
                instruction->opcode != REAPER_DABI_LIR_RETURN;
            if (has_destination && instruction->destination >= function->vreg_count)
                return lir_fail(error, pc, (uint32_t)f, REAPER_DABI_RANGE_ERROR,
                    "DABI64 LIR destination register is outside the function frame");
            switch (instruction->opcode) {
            case REAPER_DABI_LIR_CONST:
                if (instruction->text == NULL)
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_INVALID_ARGUMENT, "DABI64 constant has no payload");
                if (instruction->type_id != (uint32_t)REAPER_HIR_TYPE_I64 &&
                    instruction->type_id != (uint32_t)REAPER_HIR_TYPE_BOOL &&
                    instruction->type_id != (uint32_t)REAPER_HIR_TYPE_STRING &&
                    instruction->type_id != (uint32_t)REAPER_HIR_TYPE_UNIT)
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_UNSUPPORTED, "DABI64 constant type is not implemented");
                break;
            case REAPER_DABI_LIR_FUNCTION_REF:
                if (instruction->builtin_id != REAPER_DABI_LIR_BUILTIN_INVALID ||
                    instruction->function_id >= program->function_count)
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_RANGE_ERROR, "DABI64 function reference is outside the function table");
                break;
            case REAPER_DABI_LIR_BUILTIN_REF:
                if (instruction->function_id != UINT32_MAX ||
                    instruction->builtin_id == REAPER_DABI_LIR_BUILTIN_INVALID ||
                    instruction->builtin_id > REAPER_DABI_LIR_BUILTIN_REDUCE)
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_UNSUPPORTED, "DABI64 built-in reference is unknown");
                break;
            case REAPER_DABI_LIR_LOAD_SLOT:
            case REAPER_DABI_LIR_STORE_SLOT:
                if (instruction->slot_id >= function->local_count)
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_RANGE_ERROR, "DABI64 local slot is outside the function frame");
                if (instruction->opcode == REAPER_DABI_LIR_STORE_SLOT &&
                    instruction->left >= function->vreg_count)
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_RANGE_ERROR, "DABI64 STORE_SLOT source register is invalid");
                break;
            case REAPER_DABI_LIR_UNARY:
            case REAPER_DABI_LIR_EMIT:
            case REAPER_DABI_LIR_DROP:
            case REAPER_DABI_LIR_ITER_INIT:
            case REAPER_DABI_LIR_ITER_NEXT:
            case REAPER_DABI_LIR_ITER_CURRENT:
                if (instruction->left >= function->vreg_count)
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_RANGE_ERROR, "DABI64 unary/runtime operand is invalid");
                if (instruction->opcode == REAPER_DABI_LIR_UNARY &&
                    instruction->text == NULL)
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_INVALID_ARGUMENT, "DABI64 unary operation has no operator");
                break;
            case REAPER_DABI_LIR_BINARY:
            case REAPER_DABI_LIR_INDEX:
                if (instruction->left >= function->vreg_count ||
                    instruction->right >= function->vreg_count ||
                    (instruction->text == NULL && instruction->opcode == REAPER_DABI_LIR_BINARY))
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_RANGE_ERROR, "DABI64 binary operands are invalid");
                if (instruction->opcode == REAPER_DABI_LIR_BINARY &&
                    !binary_operator_supported(instruction->text))
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_UNSUPPORTED,
                        "DABI64 binary operator is not in the verified runtime profile");
                break;
            case REAPER_DABI_LIR_LIST:
                if (instruction->operand_offset > program->operand_count ||
                    instruction->operand_count > program->operand_count -
                        instruction->operand_offset)
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_RANGE_ERROR, "DABI64 list operand vector is invalid");
                break;
            case REAPER_DABI_LIR_CALL:
                if (instruction->operand_offset > program->operand_count ||
                    instruction->operand_count > REAPER_DABI_LIR_MAX_ARGUMENTS ||
                    instruction->operand_count > program->operand_count -
                        instruction->operand_offset)
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_RANGE_ERROR, "DABI64 call argument vector is invalid");
                if (instruction->function_id != UINT32_MAX) {
                    if (instruction->function_id >= program->function_count ||
                        instruction->builtin_id != REAPER_DABI_LIR_BUILTIN_INVALID ||
                        program->functions[instruction->function_id].parameter_count !=
                            instruction->operand_count)
                        return lir_fail(error, pc, (uint32_t)f,
                            REAPER_DABI_ARITY_ERROR, "DABI64 direct call target or arity is invalid");
                } else {
                    uint64_t minimum = 0U;
                    uint64_t maximum = 0U;
                    if (!builtin_arity(instruction->builtin_id,
                            &minimum, &maximum))
                        return lir_fail(error, pc, (uint32_t)f,
                            REAPER_DABI_UNSUPPORTED, "DABI64 call target is invalid");
                    if (instruction->operand_count < minimum ||
                        instruction->operand_count > maximum)
                        return lir_fail(error, pc, (uint32_t)f,
                            REAPER_DABI_ARITY_ERROR, "DABI64 built-in argument count is invalid");
                }
                break;
            case REAPER_DABI_LIR_JUMP:
                if (instruction->target_true < function->first_pc ||
                    instruction->target_true >= end)
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_RANGE_ERROR, "DABI64 jump target leaves its function");
                break;
            case REAPER_DABI_LIR_BRANCH:
                if (instruction->left >= function->vreg_count ||
                    instruction->target_true < function->first_pc ||
                    instruction->target_true >= end ||
                    instruction->target_false < function->first_pc ||
                    instruction->target_false >= end)
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_RANGE_ERROR, "DABI64 branch condition or target is invalid");
                break;
            case REAPER_DABI_LIR_RETURN:
                if (instruction->left != REAPER_LIR_NO_VALUE &&
                    instruction->left >= function->vreg_count)
                    return lir_fail(error, pc, (uint32_t)f,
                        REAPER_DABI_RANGE_ERROR, "DABI64 return value register is invalid");
                break;
            default:
                return lir_fail(error, pc, (uint32_t)f,
                    REAPER_DABI_UNSUPPORTED, "unknown DABI64 LIR opcode");
            }
            if (instruction->opcode != REAPER_DABI_LIR_CALL &&
                instruction->opcode != REAPER_DABI_LIR_LIST &&
                instruction->operand_count != 0U)
                return lir_fail(error, pc, (uint32_t)f,
                    REAPER_DABI_INVALID_ARGUMENT, "unexpected operands on DABI64 instruction");
            if (instruction->opcode == REAPER_DABI_LIR_CALL ||
                instruction->opcode == REAPER_DABI_LIR_LIST) {
                for (uint64_t i = 0U; i < instruction->operand_count; ++i) {
                    if (program->operands[instruction->operand_offset + i] >=
                        function->vreg_count)
                        return lir_fail(error, pc, (uint32_t)f,
                            REAPER_DABI_RANGE_ERROR, "DABI64 operand references an invalid virtual register");
                }
            }
        }
    }
    return REAPER_DABI_OK;
}

ReaperDabiStatus reaper_dabi_lir_program_execute(
    ReaperDabiRuntime *runtime,
    const ReaperDabiLirProgram *program,
    ReaperDabiValue *result,
    ReaperDabiLirError *error
) {
    ReaperDabiLirExecution execution;
    ReaperDabiStatus status;
    if (result != NULL) *result = reaper_dabi_unit();
    if (error != NULL) {
        error->instruction_index = 0U;
        error->function_id = 0U;
        error->status = REAPER_DABI_OK;
        error->message[0] = '\0';
    }
    if (runtime == NULL || result == NULL)
        return lir_fail(error, 0U, 0U, REAPER_DABI_INVALID_ARGUMENT,
                        "runtime and result output are required");
    status = reaper_dabi_lir_program_verify(program, error);
    if (status != REAPER_DABI_OK) return status;
    memset(&execution, 0, sizeof execution);
    execution.runtime = runtime;
    execution.program = program;
    execution.error = error;
    status = execute_function(&execution, program->entry_function,
        NULL, 0U, 0U, result);
    if (status != REAPER_DABI_OK) reaper_dabi_value_drop(runtime, result);
    return status;
}

const char *reaper_dabi_lir_opcode_name(ReaperDabiLirOpcode opcode) {
    switch (opcode) {
    case REAPER_DABI_LIR_CONST: return "const";
    case REAPER_DABI_LIR_FUNCTION_REF: return "function.ref";
    case REAPER_DABI_LIR_BUILTIN_REF: return "builtin.ref";
    case REAPER_DABI_LIR_LOAD_SLOT: return "load.slot";
    case REAPER_DABI_LIR_STORE_SLOT: return "store.slot";
    case REAPER_DABI_LIR_UNARY: return "unary";
    case REAPER_DABI_LIR_BINARY: return "binary";
    case REAPER_DABI_LIR_LIST: return "list";
    case REAPER_DABI_LIR_INDEX: return "index";
    case REAPER_DABI_LIR_CALL: return "call";
    case REAPER_DABI_LIR_EMIT: return "emit";
    case REAPER_DABI_LIR_DROP: return "drop";
    case REAPER_DABI_LIR_ITER_INIT: return "iterator.init";
    case REAPER_DABI_LIR_ITER_NEXT: return "iterator.next";
    case REAPER_DABI_LIR_ITER_CURRENT: return "iterator.current";
    case REAPER_DABI_LIR_JUMP: return "jump";
    case REAPER_DABI_LIR_BRANCH: return "branch";
    case REAPER_DABI_LIR_RETURN: return "return";
    default: return "invalid";
    }
}
