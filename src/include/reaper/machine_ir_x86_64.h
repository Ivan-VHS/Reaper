#ifndef REAPER_MACHINE_IR_X86_64_H
#define REAPER_MACHINE_IR_X86_64_H

#include "reaper/typed_ir.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_MACHINE_IR_X64_VERSION 1u
#define REAPER_MACHINE_IR_X64_ABI_SYSV_AMD64 "sysv-amd64-v1"

typedef enum {
    REAPER_MACHINE_IR_X64_OK = 0,
    REAPER_MACHINE_IR_X64_INVALID_ARGUMENT,
    REAPER_MACHINE_IR_X64_TARGET_MISMATCH,
    REAPER_MACHINE_IR_X64_SOURCE_VERIFICATION_FAILED,
    REAPER_MACHINE_IR_X64_UNSUPPORTED_SHAPE,
    REAPER_MACHINE_IR_X64_UNSUPPORTED_TYPE,
    REAPER_MACHINE_IR_X64_UNSUPPORTED_OPCODE,
    REAPER_MACHINE_IR_X64_INVALID_OPERAND,
    REAPER_MACHINE_IR_X64_INVALID_PROVENANCE,
    REAPER_MACHINE_IR_X64_CAPACITY_ERROR
} ReaperMachineIrX64Status;

typedef enum {
    REAPER_MACHINE_IR_X64_OP_INVALID = 0,
    REAPER_MACHINE_IR_X64_OP_MOV_IMM_I64,
    REAPER_MACHINE_IR_X64_OP_MOV_IMM_U32,
    REAPER_MACHINE_IR_X64_OP_COPY_SLOT,
    REAPER_MACHINE_IR_X64_OP_ADD_I64_CHECKED,
    REAPER_MACHINE_IR_X64_OP_SUB_I64_CHECKED,
    REAPER_MACHINE_IR_X64_OP_MUL_I64_CHECKED,
    REAPER_MACHINE_IR_X64_OP_ADD_U32_CHECKED,
    REAPER_MACHINE_IR_X64_OP_SUB_U32_CHECKED,
    REAPER_MACHINE_IR_X64_OP_MUL_U32_CHECKED,
    REAPER_MACHINE_IR_X64_OP_DIV_U32_CHECKED
} ReaperMachineIrX64Opcode;

typedef enum {
    REAPER_MACHINE_IR_X64_VALUE_INVALID = 0,
    REAPER_MACHINE_IR_X64_VALUE_I64,
    REAPER_MACHINE_IR_X64_VALUE_U32
} ReaperMachineIrX64ValueKind;

typedef struct {
    uint32_t value_id;
    ReaperMachineIrX64Opcode opcode;
    uint32_t destination_slot;
    uint32_t lhs_slot;
    uint32_t rhs_slot;
    ReaperMachineIrX64ValueKind value_kind;
    uint32_t type_id;
    int64_t immediate;
    uint32_t source_span_id;
} ReaperMachineIrX64Instruction;

typedef struct {
    uint32_t version;
    const char *target_triple;
    const char *abi;
    uint32_t stack_slot_count;
    const ReaperMachineIrX64Instruction *instructions;
    size_t instruction_count;
    uint32_t return_slot;
    uint32_t return_value_id;
    ReaperMachineIrX64ValueKind return_kind;
    const ReaperSourceMap *source_map;
} ReaperMachineIrX64Module;

typedef struct {
    ReaperMachineIrX64Status status;
    size_t instruction_index;
    uint32_t source_span_id;
    char message[192];
} ReaperMachineIrX64Error;

/*
 * Lower verified Canonical Typed IR v1 into a target-specific x86-64 Machine IR.
 * The v1 profile is one parameter-free function, one basic block and a scalar
 * return. Values are assigned deterministic stack slots; every instruction
 * carries its original source-span identity. This is an executable Machine IR
 * layer, not a general register allocator or a target-neutral LIR replacement.
 *
 * output storage is caller-owned and must hold one instruction per input value.
 * The returned module borrows both output storage and the input source map.
 */
ReaperMachineIrX64Status reaper_machine_ir_x64_lower_typed_ir(
    const ReaperTypedIrModule *input,
    ReaperMachineIrX64Instruction *output,
    size_t output_capacity,
    ReaperMachineIrX64Module *machine_ir,
    ReaperMachineIrX64Error *error
);

int reaper_machine_ir_x64_verify(
    const ReaperMachineIrX64Module *module,
    ReaperMachineIrX64Error *error
);

const char *reaper_machine_ir_x64_opcode_name(ReaperMachineIrX64Opcode opcode);
const char *reaper_machine_ir_x64_status_name(ReaperMachineIrX64Status status);

#ifdef __cplusplus
}
#endif

#endif