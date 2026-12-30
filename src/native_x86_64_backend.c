#include "reaper/native_x86_64_backend.h"
#include "reaper/machine_ir_x86_64.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NATIVE_X64_MAX_VALUES 65536u
#define NATIVE_X64_MAX_OBJECT_BYTES (4u * 1024u * 1024u)

typedef struct {
    uint8_t *data;
    size_t length;
    size_t capacity;
    size_t instruction_count;
    size_t *branch_displacements;
    size_t branch_count;
    size_t branch_capacity;
} NativeCode;

static ReaperNativeX64Status reject(
    ReaperNativeX64Error *error,
    ReaperNativeX64Status status,
    size_t item_index,
    const char *message
) {
    if (error != NULL) {
        error->status = status;
        error->item_index = item_index;
        (void)snprintf(error->message, sizeof error->message, "%s", message);
    }
    return status;
}

static int code_reserve(NativeCode *code, size_t extra) {
    if (extra > code->capacity - code->length) return 0;
    return 1;
}

static int emit_instruction(
    NativeCode *code,
    const uint8_t *bytes,
    size_t length
) {
    if (bytes == NULL || !code_reserve(code, length)) return 0;
    memcpy(code->data + code->length, bytes, length);
    code->length += length;
    if (code->instruction_count == SIZE_MAX) return 0;
    ++code->instruction_count;
    return 1;
}

static int emit_u8_instruction(NativeCode *code, uint8_t byte) {
    return emit_instruction(code, &byte, 1u);
}

static int emit_mov_rax_imm64(NativeCode *code, uint64_t value) {
    uint8_t bytes[10] = {0x48u, 0xB8u};
    for (unsigned i = 0u; i < 8u; ++i)
        bytes[2u + i] = (uint8_t)(value >> (i * 8u));
    return emit_instruction(code, bytes, sizeof bytes);
}

static int emit_mov_eax_imm32(NativeCode *code, uint32_t value) {
    uint8_t bytes[5] = {0xB8u, 0u, 0u, 0u, 0u};
    for (unsigned i = 0u; i < 4u; ++i)
        bytes[1u + i] = (uint8_t)(value >> (i * 8u));
    return emit_instruction(code, bytes, sizeof bytes);
}

static int emit_mov_ecx_imm32(NativeCode *code, uint32_t value) {
    uint8_t bytes[5] = {0xB9u, 0u, 0u, 0u, 0u};
    for (unsigned i = 0u; i < 4u; ++i)
        bytes[1u + i] = (uint8_t)(value >> (i * 8u));
    return emit_instruction(code, bytes, sizeof bytes);
}

static int stack_displacement(size_t value_index, int32_t *displacement) {
    if (displacement == NULL || value_index >= (size_t)INT32_MAX / 8u)
        return 0;
    *displacement = -(int32_t)((value_index + 1u) * 8u);
    return 1;
}

static int emit_slot_instruction(
    NativeCode *code,
    uint8_t opcode,
    uint8_t modrm,
    size_t value_index
) {
    int32_t displacement = 0;
    uint8_t bytes[7] = {0x48u, opcode, modrm, 0u, 0u, 0u, 0u};
    if (!stack_displacement(value_index, &displacement)) return 0;
    for (unsigned i = 0u; i < 4u; ++i)
        bytes[3u + i] = (uint8_t)((uint32_t)displacement >> (i * 8u));
    return emit_instruction(code, bytes, sizeof bytes);
}

static int emit_load_rax(NativeCode *code, size_t value_index) {
    return emit_slot_instruction(code, 0x8Bu, 0x85u, value_index);
}

static int emit_load_rcx(NativeCode *code, size_t value_index) {
    return emit_slot_instruction(code, 0x8Bu, 0x8Du, value_index);
}

static int emit_store_rax(NativeCode *code, size_t value_index) {
    return emit_slot_instruction(code, 0x89u, 0x85u, value_index);
}

static int emit_store_result_pointer(NativeCode *code) {
    static const uint8_t bytes[] = {0x48u, 0x89u, 0x07u}; /* mov [rdi], rax */
    return emit_instruction(code, bytes, sizeof bytes);
}

static int emit_binary_opcode(
    NativeCode *code,
    ReaperMachineIrX64Opcode opcode
) {
    static const uint8_t add_i64[] = {0x48u, 0x01u, 0xC8u};
    static const uint8_t sub_i64[] = {0x48u, 0x29u, 0xC8u};
    static const uint8_t mul_i64[] = {0x48u, 0x0Fu, 0xAFu, 0xC1u};

    switch (opcode) {
    case REAPER_MACHINE_IR_X64_OP_ADD_I64_CHECKED:
        return emit_instruction(code, add_i64, sizeof add_i64);
    case REAPER_MACHINE_IR_X64_OP_SUB_I64_CHECKED:
        return emit_instruction(code, sub_i64, sizeof sub_i64);
    case REAPER_MACHINE_IR_X64_OP_MUL_I64_CHECKED:
        return emit_instruction(code, mul_i64, sizeof mul_i64);
    default:
        return 0;
    }
}

static int emit_branch_to_failure(NativeCode *code, uint8_t condition) {
    uint8_t bytes[6] = {0x0Fu, condition, 0u, 0u, 0u, 0u};
    size_t displacement_offset = code->length + 2u;
    if (code->branch_count >= code->branch_capacity ||
        !emit_instruction(code, bytes, sizeof bytes)) return 0;
    code->branch_displacements[code->branch_count++] = displacement_offset;
    return 1;
}

static int patch_failure_branches(NativeCode *code, size_t failure_offset) {
    for (size_t i = 0u; i < code->branch_count; ++i) {
        size_t displacement_offset = code->branch_displacements[i];
        if (displacement_offset > code->length ||
            code->length - displacement_offset < 4u) return 0;
        int64_t delta = (int64_t)failure_offset -
                        (int64_t)(displacement_offset + 4u);
        if (delta < INT32_MIN || delta > INT32_MAX) return 0;
        uint32_t encoded = (uint32_t)(int32_t)delta;
        for (unsigned byte = 0u; byte < 4u; ++byte)
            code->data[displacement_offset + byte] =
                (uint8_t)(encoded >> (byte * 8u));
    }
    return 1;
}

static size_t find_type_index(
    const ReaperTypedIrModule *module,
    uint32_t type_id
) {
    for (size_t i = 0u; i < module->type_count; ++i)
        if (module->types[i].id == type_id) return i;
    return SIZE_MAX;
}

static size_t find_value_index(
    const ReaperTypedIrModule *module,
    uint32_t value_id
) {
    for (size_t i = 0u; i < module->value_count; ++i)
        if (module->values[i].id == value_id) return i;
    return SIZE_MAX;
}

static int is_i64_type(const ReaperTypedIrModule *module, uint32_t type_id) {
    size_t index = find_type_index(module, type_id);
    return index != SIZE_MAX &&
           module->types[index].kind == REAPER_TIR_TYPE_I64;
}

static int is_u32_type(const ReaperTypedIrModule *module, uint32_t type_id) {
    size_t index = find_type_index(module, type_id);
    return index != SIZE_MAX &&
           module->types[index].kind == REAPER_TIR_TYPE_U32;
}

static int module_shape_supported(
    const ReaperTypedIrModule *module,
    ReaperNativeX64Error *error
) {
    if (module->function_count != 1u || module->block_count != 1u ||
        module->functions == NULL || module->blocks == NULL ||
        module->value_count == 0u || module->values == NULL) {
        (void)reject(error, REAPER_NATIVE_X64_UNSUPPORTED_SHAPE, 0u,
                     "native x86-64 v1 requires one function, one block and at least one value");
        return 0;
    }

    const ReaperTypedIrFunction *function = &module->functions[0];
    const ReaperTypedIrBlock *block = &module->blocks[0];
    if (function->name == NULL || function->parameter_count != 0u ||
        function->block_count != 1u || function->first_block != 0u ||
        function->entry_block_id != block->id ||
        block->function_id != function->id ||
        block->first_value != 0u || block->value_count != module->value_count ||
        block->terminator != REAPER_TIR_TERM_RETURN ||
        block->operand_value_id == REAPER_TIR_NO_ID ||
        block->true_target_block_id != REAPER_TIR_NO_ID ||
        block->false_target_block_id != REAPER_TIR_NO_ID) {
        (void)reject(error, REAPER_NATIVE_X64_UNSUPPORTED_SHAPE, 0u,
                     "native x86-64 v1 requires a parameter-free, single-block function ending in RETURN");
        return 0;
    }

    size_t return_index = find_value_index(module, block->operand_value_id);
    if (return_index == SIZE_MAX || return_index >= module->value_count ||
        module->values[return_index].block_id != block->id ||
        module->values[return_index].type_id != function->return_type_id) {
        (void)reject(error, REAPER_NATIVE_X64_UNSUPPORTED_SHAPE, return_index,
                     "return value must be a value in the entry block with the exact function return type");
        return 0;
    }

    if (!is_i64_type(module, function->return_type_id) &&
        !is_u32_type(module, function->return_type_id)) {
        (void)reject(error, REAPER_NATIVE_X64_UNSUPPORTED_TYPE, 0u,
                     "native x86-64 v1 supports only i64 and u32 return types");
        return 0;
    }

    for (size_t i = 0u; i < module->value_count; ++i) {
        const ReaperTypedIrValue *value = &module->values[i];
        if (value->block_id != block->id) {
            (void)reject(error, REAPER_NATIVE_X64_UNSUPPORTED_SHAPE, i,
                         "all values must belong to the function entry block");
            return 0;
        }
        if (!is_i64_type(module, value->type_id) &&
            !is_u32_type(module, value->type_id)) {
            (void)reject(error, REAPER_NATIVE_X64_UNSUPPORTED_TYPE, i,
                         "native x86-64 v1 supports only i64 and u32 values");
            return 0;
        }
    }

    return 1;
}

static int emit_machine_ir_instruction(
    NativeCode *code,
    const ReaperMachineIrX64Instruction *instruction,
    size_t instruction_index,
    ReaperNativeX64Error *error
) {
    if (instruction == NULL) {
        (void)reject(error, REAPER_NATIVE_X64_INVALID_ARGUMENT,
                     instruction_index, "Machine IR instruction is missing");
        return -1;
    }

    switch (instruction->opcode) {
    case REAPER_MACHINE_IR_X64_OP_MOV_IMM_I64:
        if (!emit_mov_rax_imm64(code, (uint64_t)instruction->immediate) ||
            !emit_store_rax(code, instruction->destination_slot)) return 0;
        return 1;

    case REAPER_MACHINE_IR_X64_OP_MOV_IMM_U32:
        if (instruction->immediate < 0 ||
            (uint64_t)instruction->immediate > UINT32_MAX) {
            (void)reject(error, REAPER_NATIVE_X64_UNSUPPORTED_TYPE,
                         instruction_index, "u32 Machine IR immediate is outside its width");
            return -1;
        }
        if (!emit_mov_eax_imm32(code, (uint32_t)instruction->immediate) ||
            !emit_store_rax(code, instruction->destination_slot)) return 0;
        return 1;

    case REAPER_MACHINE_IR_X64_OP_COPY_SLOT:
        if (instruction->lhs_slot >= instruction_index ||
            !emit_load_rax(code, instruction->lhs_slot) ||
            !emit_store_rax(code, instruction->destination_slot)) return 0;
        return 1;

    case REAPER_MACHINE_IR_X64_OP_ADD_I64_CHECKED:
    case REAPER_MACHINE_IR_X64_OP_SUB_I64_CHECKED:
    case REAPER_MACHINE_IR_X64_OP_MUL_I64_CHECKED:
    case REAPER_MACHINE_IR_X64_OP_ADD_U32_CHECKED:
    case REAPER_MACHINE_IR_X64_OP_SUB_U32_CHECKED:
    case REAPER_MACHINE_IR_X64_OP_MUL_U32_CHECKED:
    case REAPER_MACHINE_IR_X64_OP_DIV_U32_CHECKED:
        if (instruction->lhs_slot >= instruction_index ||
            instruction->rhs_slot >= instruction_index ||
            !emit_load_rax(code, instruction->lhs_slot) ||
            !emit_load_rcx(code, instruction->rhs_slot)) return 0;

        if (instruction->opcode == REAPER_MACHINE_IR_X64_OP_ADD_I64_CHECKED ||
            instruction->opcode == REAPER_MACHINE_IR_X64_OP_SUB_I64_CHECKED ||
            instruction->opcode == REAPER_MACHINE_IR_X64_OP_MUL_I64_CHECKED) {
            if (!emit_binary_opcode(code, instruction->opcode) ||
                !emit_branch_to_failure(code, 0x80u)) return 0; /* JO */
        } else if (instruction->opcode == REAPER_MACHINE_IR_X64_OP_ADD_U32_CHECKED) {
            static const uint8_t add[] = {0x48u, 0x01u, 0xC8u};
            static const uint8_t cmp[] = {0x48u, 0x39u, 0xC8u};
            if (!emit_instruction(code, add, sizeof add) ||
                !emit_mov_ecx_imm32(code, UINT32_MAX) ||
                !emit_instruction(code, cmp, sizeof cmp) ||
                !emit_branch_to_failure(code, 0x87u)) return 0; /* JA */
        } else if (instruction->opcode == REAPER_MACHINE_IR_X64_OP_SUB_U32_CHECKED) {
            static const uint8_t cmp[] = {0x48u, 0x39u, 0xC8u};
            static const uint8_t sub[] = {0x48u, 0x29u, 0xC8u};
            if (!emit_instruction(code, cmp, sizeof cmp) ||
                !emit_branch_to_failure(code, 0x82u) || /* JB */
                !emit_instruction(code, sub, sizeof sub)) return 0;
        } else if (instruction->opcode == REAPER_MACHINE_IR_X64_OP_MUL_U32_CHECKED) {
            static const uint8_t mul[] = {0x48u, 0xF7u, 0xE1u};
            static const uint8_t test_high[] = {0x48u, 0x85u, 0xD2u};
            static const uint8_t cmp[] = {0x48u, 0x39u, 0xC8u};
            if (!emit_instruction(code, mul, sizeof mul) ||
                !emit_instruction(code, test_high, sizeof test_high) ||
                !emit_branch_to_failure(code, 0x85u) ||
                !emit_mov_ecx_imm32(code, UINT32_MAX) ||
                !emit_instruction(code, cmp, sizeof cmp) ||
                !emit_branch_to_failure(code, 0x87u)) return 0;
        } else {
            static const uint8_t test_rcx[] = {0x48u, 0x85u, 0xC9u};
            static const uint8_t xor_edx[] = {0x31u, 0xD2u};
            static const uint8_t div_ecx[] = {0xF7u, 0xF1u};
            if (!emit_instruction(code, test_rcx, sizeof test_rcx) ||
                !emit_branch_to_failure(code, 0x84u) || /* JZ */
                !emit_instruction(code, xor_edx, sizeof xor_edx) ||
                !emit_instruction(code, div_ecx, sizeof div_ecx)) return 0;
        }

        if (!emit_store_rax(code, instruction->destination_slot)) return 0;
        return 1;

    default:
        (void)reject(error, REAPER_NATIVE_X64_UNSUPPORTED_OPCODE,
                     instruction_index,
                     "Machine IR opcode is not implemented by native x86-64 v1");
        return -1;
    }
}

ReaperNativeX64Status reaper_backend_x86_64_sysv_elf64_emit(
    const ReaperTypedIrModule *module,
    ReaperElf64Buffer *output,
    ReaperNativeX64Report *report,
    ReaperNativeX64Error *error
) {
    NativeCode code = {0};
    ReaperElf64Section section;
    ReaperElf64Symbol symbol;
    ReaperElf64Object object;
    ReaperElf64Error elf_error;
    ReaperMachineIrX64Instruction *machine_instructions = NULL;
    ReaperMachineIrX64Module machine_ir = {0};
    ReaperMachineIrX64Error machine_ir_error = {0};
    size_t return_index;
    size_t stack_bytes;

    ReaperNativeX64Error local_error = {0};

    if (error == NULL) error = &local_error;
    if (report != NULL) memset(report, 0, sizeof *report);
    error->status = REAPER_NATIVE_X64_OK;
    error->item_index = 0u;
    error->message[0] = '\0';
    if (output == NULL || module == NULL) {
        return reject(error, REAPER_NATIVE_X64_INVALID_ARGUMENT, 0u,
                      "Typed IR module and output buffer are required");
    }
    if (output->data != NULL || output->size != 0u) {
        return reject(error, REAPER_NATIVE_X64_INVALID_ARGUMENT, 0u,
                      "output buffer must be empty; destroy any previous ELF buffer first");
    }
    if (module->version != REAPER_TIR_VERSION ||
        module->target_triple == NULL ||
        strcmp(module->target_triple, "x86_64-unknown-linux-gnu") != 0 ||
        module->pointer_size != 8u || module->pointer_alignment != 8u) {
        return reject(error, REAPER_NATIVE_X64_TARGET_MISMATCH, 0u,
                      "native x86-64 v1 requires x86_64-unknown-linux-gnu with an 8-byte pointer layout");
    }
    if (!reaper_typed_ir_verify(module, NULL)) {
        return reject(error, REAPER_NATIVE_X64_VERIFICATION_FAILED, 0u,
                      "Canonical Typed IR v1 verification failed");
    }
    if (!module_shape_supported(module, error)) {
        return error->status;
    }
    if (module->value_count > NATIVE_X64_MAX_VALUES ||
        module->value_count > (SIZE_MAX - 128u) / 48u) {
        return reject(error, REAPER_NATIVE_X64_CAPACITY_ERROR, 0u,
                      "Typed IR value count exceeds the native x86-64 backend budget");
    }

    machine_instructions = (ReaperMachineIrX64Instruction *)calloc(
        module->value_count, sizeof *machine_instructions
    );
    if (machine_instructions == NULL) {
        return reject(error, REAPER_NATIVE_X64_CAPACITY_ERROR, 0u,
                      "unable to allocate bounded x86-64 Machine IR storage");
    }
    ReaperMachineIrX64Status machine_status =
        reaper_machine_ir_x64_lower_typed_ir(
            module, machine_instructions, module->value_count,
            &machine_ir, &machine_ir_error
        );
    if (machine_status != REAPER_MACHINE_IR_X64_OK) {
        free(machine_instructions);
        return reject(error, REAPER_NATIVE_X64_VERIFICATION_FAILED,
                      machine_ir_error.instruction_index,
                      machine_ir_error.message);
    }

    code.capacity = machine_ir.instruction_count * 48u + 128u;
    if (code.capacity > NATIVE_X64_MAX_OBJECT_BYTES) {
        free(machine_instructions);
        return reject(error, REAPER_NATIVE_X64_CAPACITY_ERROR, 0u,
                      "generated machine code exceeds the 4 MiB v1 object budget");
    }
    code.data = (uint8_t *)malloc(code.capacity);
    code.branch_capacity = machine_ir.instruction_count * 2u + 1u;
    code.branch_displacements = (size_t *)calloc(
        code.branch_capacity, sizeof *code.branch_displacements
    );
    if (code.data == NULL || code.branch_displacements == NULL) {
        free(machine_instructions);
        free(code.data);
        free(code.branch_displacements);
        return reject(error, REAPER_NATIVE_X64_CAPACITY_ERROR, 0u,
                      "unable to allocate bounded native code-generation workspace");
    }

    stack_bytes = ((size_t)machine_ir.stack_slot_count * 8u + 15u) & ~(size_t)15u;
    if (stack_bytes > (size_t)INT32_MAX) {
        free(machine_instructions);
        free(code.data);
        free(code.branch_displacements);
        return reject(error, REAPER_NATIVE_X64_CAPACITY_ERROR, 0u,
                      "native stack frame exceeds the signed displacement limit");
    }

    {
        static const uint8_t push_rbp[] = {0x55u};
        static const uint8_t mov_rbp_rsp[] = {0x48u, 0x89u, 0xE5u};
        uint8_t sub_rsp[7] = {0x48u, 0x81u, 0xECu, 0u, 0u, 0u, 0u};
        uint32_t frame = (uint32_t)stack_bytes;
        for (unsigned i = 0u; i < 4u; ++i)
            sub_rsp[3u + i] = (uint8_t)(frame >> (i * 8u));
        if (!emit_instruction(&code, push_rbp, sizeof push_rbp) ||
            !emit_instruction(&code, mov_rbp_rsp, sizeof mov_rbp_rsp) ||
            !emit_instruction(&code, sub_rsp, sizeof sub_rsp)) {
            free(machine_instructions);
            free(code.data);
            free(code.branch_displacements);
            return reject(error, REAPER_NATIVE_X64_ENCODING_ERROR, 0u,
                          "unable to encode the native function prologue");
        }
    }

    {
        static const uint8_t test_result_pointer[] = {0x48u, 0x85u, 0xFFu};
        if (!emit_instruction(&code, test_result_pointer, sizeof test_result_pointer) ||
            !emit_branch_to_failure(&code, 0x84u)) { /* JZ: null result pointer */
            free(machine_instructions);
            free(code.data);
            free(code.branch_displacements);
            return reject(error, REAPER_NATIVE_X64_ENCODING_ERROR, 0u,
                          "unable to encode the result-pointer safety check");
        }
    }

    for (size_t i = 0u; i < machine_ir.instruction_count; ++i) {
        int emitted = emit_machine_ir_instruction(
            &code, &machine_ir.instructions[i], i, error
        );
        if (emitted <= 0) {
            ReaperNativeX64Status status = error != NULL &&
                error->status != REAPER_NATIVE_X64_OK
                ? error->status : REAPER_NATIVE_X64_ENCODING_ERROR;
            free(machine_instructions);
            free(code.data);
            free(code.branch_displacements);
            if (status == REAPER_NATIVE_X64_ENCODING_ERROR)
                (void)reject(error, status, i,
                             "Machine IR instruction encoding exceeded the bounded output buffer");
            return status;
        }
    }
    return_index = machine_ir.return_slot;
    free(machine_instructions);
    machine_instructions = NULL;
    if (return_index == SIZE_MAX ||
        !emit_load_rax(&code, return_index) ||
        !emit_store_result_pointer(&code) ||
        !emit_instruction(&code, (const uint8_t[]){0x31u, 0xC0u}, 2u) ||
        !emit_u8_instruction(&code, 0xC9u) ||
        !emit_u8_instruction(&code, 0xC3u)) {
        free(code.data);
        free(code.branch_displacements);
        return reject(error, REAPER_NATIVE_X64_ENCODING_ERROR, 0u,
                      "unable to encode the native return sequence");
    }

    if (code.branch_count != 0u) {
        size_t failure_offset = code.length;
        if (!patch_failure_branches(&code, failure_offset) ||
            !emit_mov_eax_imm32(&code, 1u) ||
            !emit_u8_instruction(&code, 0xC9u) ||
            !emit_u8_instruction(&code, 0xC3u)) {
            free(code.data);
            free(code.branch_displacements);
            return reject(error, REAPER_NATIVE_X64_ENCODING_ERROR, 0u,
                          "unable to encode or patch checked arithmetic failure edges");
        }
    }

    section = (ReaperElf64Section) {
        ".text",
        REAPER_ELF64_SHT_PROGBITS,
        REAPER_ELF64_SHF_ALLOC | REAPER_ELF64_SHF_EXECINSTR,
        16u,
        0u,
        code.data,
        (uint64_t)code.length
    };
    symbol = (ReaperElf64Symbol) {
        REAPER_NATIVE_X64_ENTRY_SYMBOL,
        0u,
        0u,
        (uint64_t)code.length,
        REAPER_ELF64_STB_GLOBAL,
        REAPER_ELF64_STT_FUNC,
        0u
    };
    object = (ReaperElf64Object) {
        &section, 1u, &symbol, 1u, NULL, 0u
    };

    memset(&elf_error, 0, sizeof elf_error);
    ReaperElf64Status elf_status =
        reaper_elf64_write_object(&object, output, &elf_error);

    free(code.data);
    free(code.branch_displacements);

    if (elf_status != REAPER_ELF64_OK) {
        if (output->data != NULL || output->size != 0u)
            reaper_elf64_buffer_destroy(output);
        return reject(error, REAPER_NATIVE_X64_OBJECT_ERROR,
                      elf_error.item_index, elf_error.message);
    }

    if (report != NULL) {
        report->version = REAPER_NATIVE_X64_BACKEND_VERSION;
        report->value_count = (uint32_t)module->value_count;
        report->stack_slot_count = (uint32_t)module->value_count;
        report->machine_instruction_count = (uint32_t)code.instruction_count;
        report->checked_failure_edges = (uint32_t)code.branch_count;
        report->machine_code_bytes = (uint64_t)code.length;
        report->object_bytes = output->size;
        report->target_triple = "x86_64-unknown-linux-gnu";
        report->abi = "sysv-amd64-native-entry-v1";
        report->object_format = "elf64-et-rel";
    }

    return REAPER_NATIVE_X64_OK;
}

const char *reaper_native_x64_status_name(ReaperNativeX64Status status) {
    switch (status) {
    case REAPER_NATIVE_X64_OK: return "ok";
    case REAPER_NATIVE_X64_INVALID_ARGUMENT: return "invalid-argument";
    case REAPER_NATIVE_X64_TARGET_MISMATCH: return "target-mismatch";
    case REAPER_NATIVE_X64_VERIFICATION_FAILED: return "verification-failed";
    case REAPER_NATIVE_X64_UNSUPPORTED_SHAPE: return "unsupported-shape";
    case REAPER_NATIVE_X64_UNSUPPORTED_TYPE: return "unsupported-type";
    case REAPER_NATIVE_X64_UNSUPPORTED_OPCODE: return "unsupported-opcode";
    case REAPER_NATIVE_X64_CAPACITY_ERROR: return "capacity-error";
    case REAPER_NATIVE_X64_ENCODING_ERROR: return "encoding-error";
    case REAPER_NATIVE_X64_OBJECT_ERROR: return "object-error";
    default: return "unknown";
    }
}
