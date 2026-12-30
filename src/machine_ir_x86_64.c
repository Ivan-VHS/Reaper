#include "reaper/machine_ir_x86_64.h"

#include <stdio.h>
#include <string.h>

#define MACHINE_IR_X64_MAX_VALUES 65536u
#define MACHINE_IR_X64_TARGET "x86_64-unknown-linux-gnu"

static ReaperMachineIrX64Status reject(
    ReaperMachineIrX64Error *error,
    ReaperMachineIrX64Status status,
    size_t instruction_index,
    uint32_t span_id,
    const char *message
) {
    if (error != NULL) {
        error->status = status;
        error->instruction_index = instruction_index;
        error->source_span_id = span_id;
        (void)snprintf(error->message, sizeof error->message, "%s",
                       message != NULL ? message : "invalid x86-64 Machine IR");
    }
    return status;
}

static size_t find_type_index(
    const ReaperTypedIrModule *module,
    uint32_t type_id
) {
    for (size_t i = 0u; i < module->type_count; ++i) {
        if (module->types[i].id == type_id) return i;
    }
    return SIZE_MAX;
}

static size_t find_value_index(
    const ReaperTypedIrModule *module,
    uint32_t value_id
) {
    for (size_t i = 0u; i < module->value_count; ++i) {
        if (module->values[i].id == value_id) return i;
    }
    return SIZE_MAX;
}

static int value_is_i64(const ReaperTypedIrModule *module, uint32_t type_id) {
    size_t index = find_type_index(module, type_id);
    return index != SIZE_MAX && module->types[index].kind == REAPER_TIR_TYPE_I64;
}

static int value_is_u32(const ReaperTypedIrModule *module, uint32_t type_id) {
    size_t index = find_type_index(module, type_id);
    return index != SIZE_MAX && module->types[index].kind == REAPER_TIR_TYPE_U32;
}

static ReaperMachineIrX64Opcode lower_opcode(
    const ReaperTypedIrValue *value,
    int i64,
    int u32
) {
    switch (value->opcode) {
    case REAPER_TIR_OP_CONST_I64:
        return i64 ? REAPER_MACHINE_IR_X64_OP_MOV_IMM_I64 :
                     REAPER_MACHINE_IR_X64_OP_INVALID;
    case REAPER_TIR_OP_CONST_U32:
        return u32 ? REAPER_MACHINE_IR_X64_OP_MOV_IMM_U32 :
                     REAPER_MACHINE_IR_X64_OP_INVALID;
    case REAPER_TIR_OP_COPY:
        return (i64 || u32) ? REAPER_MACHINE_IR_X64_OP_COPY_SLOT :
                              REAPER_MACHINE_IR_X64_OP_INVALID;
    case REAPER_TIR_OP_ADD_I64:
        return i64 ? REAPER_MACHINE_IR_X64_OP_ADD_I64_CHECKED :
                     REAPER_MACHINE_IR_X64_OP_INVALID;
    case REAPER_TIR_OP_SUB_I64:
        return i64 ? REAPER_MACHINE_IR_X64_OP_SUB_I64_CHECKED :
                     REAPER_MACHINE_IR_X64_OP_INVALID;
    case REAPER_TIR_OP_MUL_I64:
        return i64 ? REAPER_MACHINE_IR_X64_OP_MUL_I64_CHECKED :
                     REAPER_MACHINE_IR_X64_OP_INVALID;
    case REAPER_TIR_OP_ADD_U32:
        return u32 ? REAPER_MACHINE_IR_X64_OP_ADD_U32_CHECKED :
                     REAPER_MACHINE_IR_X64_OP_INVALID;
    case REAPER_TIR_OP_SUB_U32:
        return u32 ? REAPER_MACHINE_IR_X64_OP_SUB_U32_CHECKED :
                     REAPER_MACHINE_IR_X64_OP_INVALID;
    case REAPER_TIR_OP_MUL_U32:
        return u32 ? REAPER_MACHINE_IR_X64_OP_MUL_U32_CHECKED :
                     REAPER_MACHINE_IR_X64_OP_INVALID;
    case REAPER_TIR_OP_DIV_U32:
        return u32 ? REAPER_MACHINE_IR_X64_OP_DIV_U32_CHECKED :
                     REAPER_MACHINE_IR_X64_OP_INVALID;
    default:
        return REAPER_MACHINE_IR_X64_OP_INVALID;
    }
}

static int opcode_has_two_operands(ReaperMachineIrX64Opcode opcode) {
    return opcode >= REAPER_MACHINE_IR_X64_OP_ADD_I64_CHECKED &&
           opcode <= REAPER_MACHINE_IR_X64_OP_DIV_U32_CHECKED;
}

static int opcode_has_one_operand(ReaperMachineIrX64Opcode opcode) {
    return opcode == REAPER_MACHINE_IR_X64_OP_COPY_SLOT;
}

static int opcode_is_i64(ReaperMachineIrX64Opcode opcode) {
    return opcode == REAPER_MACHINE_IR_X64_OP_MOV_IMM_I64 ||
           opcode == REAPER_MACHINE_IR_X64_OP_ADD_I64_CHECKED ||
           opcode == REAPER_MACHINE_IR_X64_OP_SUB_I64_CHECKED ||
           opcode == REAPER_MACHINE_IR_X64_OP_MUL_I64_CHECKED;
}

static int opcode_is_u32(ReaperMachineIrX64Opcode opcode) {
    return opcode == REAPER_MACHINE_IR_X64_OP_MOV_IMM_U32 ||
           opcode == REAPER_MACHINE_IR_X64_OP_ADD_U32_CHECKED ||
           opcode == REAPER_MACHINE_IR_X64_OP_SUB_U32_CHECKED ||
           opcode == REAPER_MACHINE_IR_X64_OP_MUL_U32_CHECKED ||
           opcode == REAPER_MACHINE_IR_X64_OP_DIV_U32_CHECKED;
}

static int instruction_is_i64(const ReaperMachineIrX64Instruction *instruction) {
    return instruction != NULL &&
        (instruction->opcode == REAPER_MACHINE_IR_X64_OP_MOV_IMM_I64 ||
         instruction->opcode == REAPER_MACHINE_IR_X64_OP_ADD_I64_CHECKED ||
         instruction->opcode == REAPER_MACHINE_IR_X64_OP_SUB_I64_CHECKED ||
         instruction->opcode == REAPER_MACHINE_IR_X64_OP_MUL_I64_CHECKED);
}

static int instruction_is_u32(const ReaperMachineIrX64Instruction *instruction) {
    return instruction != NULL &&
        (instruction->opcode == REAPER_MACHINE_IR_X64_OP_MOV_IMM_U32 ||
         instruction->opcode == REAPER_MACHINE_IR_X64_OP_ADD_U32_CHECKED ||
         instruction->opcode == REAPER_MACHINE_IR_X64_OP_SUB_U32_CHECKED ||
         instruction->opcode == REAPER_MACHINE_IR_X64_OP_MUL_U32_CHECKED ||
         instruction->opcode == REAPER_MACHINE_IR_X64_OP_DIV_U32_CHECKED);
}

static int slot_kind_matches(
    const ReaperMachineIrX64Module *module,
    uint32_t slot,
    ReaperMachineIrX64ValueKind kind
) {
    if (module == NULL || slot >= module->instruction_count) return 0;
    const ReaperMachineIrX64Instruction *instruction = &module->instructions[slot];
    if (instruction->value_kind != kind) return 0;
    if (kind == REAPER_MACHINE_IR_X64_VALUE_I64)
        return instruction_is_i64(instruction) ||
               (instruction->opcode == REAPER_MACHINE_IR_X64_OP_COPY_SLOT &&
                instruction->lhs_slot < slot &&
                module->instructions[instruction->lhs_slot].value_kind == kind);
    if (kind == REAPER_MACHINE_IR_X64_VALUE_U32)
        return instruction_is_u32(instruction) ||
               (instruction->opcode == REAPER_MACHINE_IR_X64_OP_COPY_SLOT &&
                instruction->lhs_slot < slot &&
                module->instructions[instruction->lhs_slot].value_kind == kind);
    return 0;
}
int reaper_machine_ir_x64_verify(
    const ReaperMachineIrX64Module *module,
    ReaperMachineIrX64Error *error
) {
    if (error != NULL) {
        error->status = REAPER_MACHINE_IR_X64_OK;
        error->instruction_index = 0u;
        error->source_span_id = REAPER_TIR_NO_ID;
        error->message[0] = '\0';
    }
    if (module == NULL || module->version != REAPER_MACHINE_IR_X64_VERSION ||
        module->target_triple == NULL ||
        strcmp(module->target_triple, MACHINE_IR_X64_TARGET) != 0 ||
        module->abi == NULL ||
        strcmp(module->abi, REAPER_MACHINE_IR_X64_ABI_SYSV_AMD64) != 0 ||
        module->instructions == NULL || module->instruction_count == 0u ||
        module->instruction_count > MACHINE_IR_X64_MAX_VALUES ||
        module->stack_slot_count != module->instruction_count ||
        module->return_slot >= module->stack_slot_count ||
        module->return_value_id == REAPER_TIR_NO_ID ||
        (module->return_kind != REAPER_MACHINE_IR_X64_VALUE_I64 &&
         module->return_kind != REAPER_MACHINE_IR_X64_VALUE_U32) ||
        module->source_map == NULL) {
        (void)reject(error, REAPER_MACHINE_IR_X64_INVALID_ARGUMENT, 0u,
                     REAPER_TIR_NO_ID,
                     "Machine IR header, target, ABI, slots or provenance is invalid");
        return 0;
    }

    for (size_t i = 0u; i < module->instruction_count; ++i) {
        const ReaperMachineIrX64Instruction *instruction =
            &module->instructions[i];
        const ReaperSourceFile *source_file = NULL;
        for (size_t prior = 0u; prior < i; ++prior) {
            if (module->instructions[prior].value_id == instruction->value_id) {
                (void)reject(error, REAPER_MACHINE_IR_X64_INVALID_ARGUMENT,
                             i, instruction->source_span_id,
                             "Machine IR value identities must be unique");
                return 0;
            }
        }
        if (instruction->value_id == REAPER_TIR_NO_ID) {
            (void)reject(error, REAPER_MACHINE_IR_X64_INVALID_ARGUMENT,
                         i, instruction->source_span_id,
                         "Machine IR value identity cannot use the no-value sentinel");
            return 0;
        }
        const ReaperSpan *span = NULL;
        if (instruction->destination_slot != i ||
            instruction->source_span_id == REAPER_TIR_NO_ID ||
            !reaper_source_map_resolve(module->source_map,
                instruction->source_span_id, &source_file, &span) ||
            source_file == NULL || span == NULL) {
            (void)reject(error, REAPER_MACHINE_IR_X64_INVALID_PROVENANCE,
                         i, instruction->source_span_id,
                         "Machine IR instruction must have a dense output slot and a valid source Span");
            return 0;
        }

        const int i64 = opcode_is_i64(instruction->opcode);
        const int u32 = opcode_is_u32(instruction->opcode);
        if (!i64 && !u32 &&
            instruction->opcode != REAPER_MACHINE_IR_X64_OP_COPY_SLOT) {
            (void)reject(error, REAPER_MACHINE_IR_X64_UNSUPPORTED_OPCODE,
                         i, instruction->source_span_id,
                         "Machine IR opcode is not supported by x86-64 v1");
            return 0;
        }
        if ((i64 && instruction->value_kind != REAPER_MACHINE_IR_X64_VALUE_I64) ||
            (u32 && instruction->value_kind != REAPER_MACHINE_IR_X64_VALUE_U32) ||
            (instruction->opcode == REAPER_MACHINE_IR_X64_OP_COPY_SLOT &&
             instruction->value_kind != REAPER_MACHINE_IR_X64_VALUE_I64 &&
             instruction->value_kind != REAPER_MACHINE_IR_X64_VALUE_U32)) {
            (void)reject(error, REAPER_MACHINE_IR_X64_UNSUPPORTED_TYPE,
                         i, instruction->source_span_id,
                         "Machine IR value kind does not match the selected opcode");
            return 0;
        }
        if (instruction->opcode == REAPER_MACHINE_IR_X64_OP_MOV_IMM_U32 &&
            (instruction->immediate < 0 ||
             (uint64_t)instruction->immediate > UINT32_MAX)) {
            (void)reject(error, REAPER_MACHINE_IR_X64_INVALID_OPERAND,
                         i, instruction->source_span_id,
                         "u32 immediate is outside its declared width");
            return 0;
        }

        if (opcode_has_one_operand(instruction->opcode) ||
            opcode_has_two_operands(instruction->opcode)) {
            if (instruction->lhs_slot >= i ||
                module->instructions[instruction->lhs_slot].type_id != instruction->type_id ||
                !slot_kind_matches(module, instruction->lhs_slot, instruction->value_kind)) {
                (void)reject(error, REAPER_MACHINE_IR_X64_INVALID_OPERAND,
                             i, instruction->source_span_id,
                             "Machine IR left operand must be a prior slot of the same type");
                return 0;
            }
        } else if (instruction->lhs_slot != REAPER_TIR_NO_ID) {
            (void)reject(error, REAPER_MACHINE_IR_X64_INVALID_OPERAND,
                         i, instruction->source_span_id,
                         "Machine IR constant cannot have a left operand");
            return 0;
        }

        if (opcode_has_two_operands(instruction->opcode)) {
            if (instruction->rhs_slot >= i ||
                module->instructions[instruction->rhs_slot].type_id != instruction->type_id ||
                !slot_kind_matches(module, instruction->rhs_slot, instruction->value_kind)) {
                (void)reject(error, REAPER_MACHINE_IR_X64_INVALID_OPERAND,
                             i, instruction->source_span_id,
                             "Machine IR right operand must be a prior slot of the same type");
                return 0;
            }
        } else if (instruction->rhs_slot != REAPER_TIR_NO_ID) {
            (void)reject(error, REAPER_MACHINE_IR_X64_INVALID_OPERAND,
                         i, instruction->source_span_id,
                         "Machine IR operation cannot have a right operand");
            return 0;
        }

        if (instruction->opcode == REAPER_MACHINE_IR_X64_OP_COPY_SLOT) {
            const ReaperMachineIrX64Instruction *source =
                &module->instructions[instruction->lhs_slot];
            if (source->type_id != instruction->type_id) {
                (void)reject(error, REAPER_MACHINE_IR_X64_UNSUPPORTED_TYPE,
                             i, instruction->source_span_id,
                             "Machine IR copy must preserve its exact value type");
                return 0;
            }
        }
    }

    const ReaperMachineIrX64Instruction *return_instruction =
        &module->instructions[module->return_slot];
    if (return_instruction->value_id != module->return_value_id ||
        return_instruction->value_kind != module->return_kind) {
        (void)reject(error, REAPER_MACHINE_IR_X64_INVALID_OPERAND,
                     module->return_slot, return_instruction->source_span_id,
                     "Machine IR return slot must identify the declared return value and type");
        return 0;
    }

    return 1;
}

ReaperMachineIrX64Status reaper_machine_ir_x64_lower_typed_ir(
    const ReaperTypedIrModule *input,
    ReaperMachineIrX64Instruction *output,
    size_t output_capacity,
    ReaperMachineIrX64Module *machine_ir,
    ReaperMachineIrX64Error *error
) {
    if (machine_ir != NULL) memset(machine_ir, 0, sizeof *machine_ir);
    if (error != NULL) {
        error->status = REAPER_MACHINE_IR_X64_OK;
        error->instruction_index = 0u;
        error->source_span_id = REAPER_TIR_NO_ID;
        error->message[0] = '\0';
    }
    if (input == NULL || output == NULL || machine_ir == NULL ||
        input->target_triple == NULL ||
        strcmp(input->target_triple, MACHINE_IR_X64_TARGET) != 0 ||
        input->pointer_size != 8u || input->pointer_alignment != 8u) {
        return reject(error, REAPER_MACHINE_IR_X64_TARGET_MISMATCH,
                      0u, REAPER_TIR_NO_ID,
                      "x86-64 Machine IR v1 requires the Linux x86-64 target and 64-bit pointer layout");
    }
    if (!reaper_typed_ir_verify(input, NULL)) {
        return reject(error, REAPER_MACHINE_IR_X64_SOURCE_VERIFICATION_FAILED,
                      0u, REAPER_TIR_NO_ID,
                      "Canonical Typed IR v1 verification failed before Machine IR lowering");
    }
    if (input->function_count != 1u || input->block_count != 1u ||
        input->functions == NULL || input->blocks == NULL ||
        input->values == NULL || input->value_count == 0u ||
        input->value_count > MACHINE_IR_X64_MAX_VALUES) {
        return reject(error, REAPER_MACHINE_IR_X64_UNSUPPORTED_SHAPE,
                      0u, REAPER_TIR_NO_ID,
                      "x86-64 Machine IR v1 requires one function, one block and bounded values");
    }

    const ReaperTypedIrFunction *function = &input->functions[0];
    const ReaperTypedIrBlock *block = &input->blocks[0];
    if (function->name == NULL || function->parameter_count != 0u ||
        function->first_block != 0u || function->block_count != 1u ||
        function->entry_block_id != block->id ||
        block->function_id != function->id || block->first_value != 0u ||
        block->value_count != input->value_count ||
        block->terminator != REAPER_TIR_TERM_RETURN ||
        block->true_target_block_id != REAPER_TIR_NO_ID ||
        block->false_target_block_id != REAPER_TIR_NO_ID) {
        return reject(error, REAPER_MACHINE_IR_X64_UNSUPPORTED_SHAPE,
                      0u, block->span_id,
                      "x86-64 Machine IR v1 requires a parameter-free single-block RETURN function");
    }
    if (output_capacity < input->value_count) {
        return reject(error, REAPER_MACHINE_IR_X64_CAPACITY_ERROR,
                      0u, block->span_id,
                      "Machine IR output capacity is smaller than the Typed IR value count");
    }
    const size_t return_index = find_value_index(input, block->operand_value_id);
    if (return_index == SIZE_MAX ||
        input->values[return_index].block_id != block->id ||
        input->values[return_index].type_id != function->return_type_id) {
        return reject(error, REAPER_MACHINE_IR_X64_UNSUPPORTED_SHAPE,
                      0u, block->span_id,
                      "Machine IR return slot does not resolve to the function return value");
    }

    for (size_t i = 0u; i < input->value_count; ++i) {
        const ReaperTypedIrValue *value = &input->values[i];
        const int i64 = value_is_i64(input, value->type_id);
        const int u32 = value_is_u32(input, value->type_id);
        if (value->block_id != block->id || (!i64 && !u32)) {
            return reject(error, REAPER_MACHINE_IR_X64_UNSUPPORTED_TYPE,
                          i, value->span_id,
                          "x86-64 Machine IR v1 supports same-block i64 and u32 values only");
        }

        const ReaperMachineIrX64Opcode opcode = lower_opcode(value, i64, u32);
        if (opcode == REAPER_MACHINE_IR_X64_OP_INVALID) {
            return reject(error, REAPER_MACHINE_IR_X64_UNSUPPORTED_OPCODE,
                          i, value->span_id,
                          "Typed IR opcode has no x86-64 Machine IR v1 lowering");
        }

        uint32_t lhs_slot = REAPER_TIR_NO_ID;
        uint32_t rhs_slot = REAPER_TIR_NO_ID;
        if (opcode_has_one_operand(opcode) || opcode_has_two_operands(opcode)) {
            const size_t lhs = find_value_index(input, value->lhs);
            if (lhs == SIZE_MAX || lhs >= i ||
                input->values[lhs].type_id != value->type_id) {
                return reject(error, REAPER_MACHINE_IR_X64_INVALID_OPERAND,
                              i, value->span_id,
                              "Typed IR lhs must map to an earlier slot with the same value type");
            }
            lhs_slot = (uint32_t)lhs;
        }
        if (opcode_has_two_operands(opcode)) {
            const size_t rhs = find_value_index(input, value->rhs);
            if (rhs == SIZE_MAX || rhs >= i ||
                input->values[rhs].type_id != value->type_id) {
                return reject(error, REAPER_MACHINE_IR_X64_INVALID_OPERAND,
                              i, value->span_id,
                              "Typed IR rhs must map to an earlier slot with the same value type");
            }
            rhs_slot = (uint32_t)rhs;
        }

        output[i] = (ReaperMachineIrX64Instruction) {
            value->id,
            opcode,
            (uint32_t)i,
            lhs_slot,
            rhs_slot,
            i64 ? REAPER_MACHINE_IR_X64_VALUE_I64 : REAPER_MACHINE_IR_X64_VALUE_U32,
            value->type_id,
            value->immediate,
            value->span_id
        };
    }

    *machine_ir = (ReaperMachineIrX64Module) {
        REAPER_MACHINE_IR_X64_VERSION,
        MACHINE_IR_X64_TARGET,
        REAPER_MACHINE_IR_X64_ABI_SYSV_AMD64,
        (uint32_t)input->value_count,
        output,
        input->value_count,
        (uint32_t)return_index,
        input->values[return_index].id,
        value_is_i64(input, function->return_type_id)
            ? REAPER_MACHINE_IR_X64_VALUE_I64
            : REAPER_MACHINE_IR_X64_VALUE_U32,
        &input->source_map
    };
    if (!reaper_machine_ir_x64_verify(machine_ir, error)) {
        memset(machine_ir, 0, sizeof *machine_ir);
        return error != NULL ? error->status : REAPER_MACHINE_IR_X64_INVALID_ARGUMENT;
    }
    return REAPER_MACHINE_IR_X64_OK;
}

const char *reaper_machine_ir_x64_opcode_name(ReaperMachineIrX64Opcode opcode) {
    switch (opcode) {
    case REAPER_MACHINE_IR_X64_OP_MOV_IMM_I64: return "mov.imm.i64";
    case REAPER_MACHINE_IR_X64_OP_MOV_IMM_U32: return "mov.imm.u32";
    case REAPER_MACHINE_IR_X64_OP_COPY_SLOT: return "copy.slot";
    case REAPER_MACHINE_IR_X64_OP_ADD_I64_CHECKED: return "add.i64.checked";
    case REAPER_MACHINE_IR_X64_OP_SUB_I64_CHECKED: return "sub.i64.checked";
    case REAPER_MACHINE_IR_X64_OP_MUL_I64_CHECKED: return "mul.i64.checked";
    case REAPER_MACHINE_IR_X64_OP_ADD_U32_CHECKED: return "add.u32.checked";
    case REAPER_MACHINE_IR_X64_OP_SUB_U32_CHECKED: return "sub.u32.checked";
    case REAPER_MACHINE_IR_X64_OP_MUL_U32_CHECKED: return "mul.u32.checked";
    case REAPER_MACHINE_IR_X64_OP_DIV_U32_CHECKED: return "div.u32.checked";
    default: return "invalid";
    }
}

const char *reaper_machine_ir_x64_status_name(ReaperMachineIrX64Status status) {
    switch (status) {
    case REAPER_MACHINE_IR_X64_OK: return "ok";
    case REAPER_MACHINE_IR_X64_INVALID_ARGUMENT: return "invalid-argument";
    case REAPER_MACHINE_IR_X64_TARGET_MISMATCH: return "target-mismatch";
    case REAPER_MACHINE_IR_X64_SOURCE_VERIFICATION_FAILED: return "source-verification-failed";
    case REAPER_MACHINE_IR_X64_UNSUPPORTED_SHAPE: return "unsupported-shape";
    case REAPER_MACHINE_IR_X64_UNSUPPORTED_TYPE: return "unsupported-type";
    case REAPER_MACHINE_IR_X64_UNSUPPORTED_OPCODE: return "unsupported-opcode";
    case REAPER_MACHINE_IR_X64_INVALID_OPERAND: return "invalid-operand";
    case REAPER_MACHINE_IR_X64_INVALID_PROVENANCE: return "invalid-provenance";
    case REAPER_MACHINE_IR_X64_CAPACITY_ERROR: return "capacity-error";
    default: return "unknown";
    }
}
