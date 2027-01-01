#ifndef REAPER_UNIVERSUM_IR_V1_H
#define REAPER_UNIVERSUM_IR_V1_H

#include "reaper/cfg_dominance.h"
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_UNIVERSUM_IR_V1_MAX_BLOCKS 256u
#define REAPER_UNIVERSUM_IR_V1_MAX_FUNCTIONS 256u
#define REAPER_UNIVERSUM_IR_V1_MAX_VALUES 4096u
#define REAPER_UNIVERSUM_IR_V1_MAX_TYPES 128u
#define REAPER_UNIVERSUM_IR_V1_MAX_SOURCES 64u
#define REAPER_UNIVERSUM_IR_V1_MAX_INSTRUCTIONS 4096u
#define REAPER_UNIVERSUM_IR_V1_MAX_BLOCK_ARGS 64u
#define REAPER_UNIVERSUM_IR_V1_EFFECT_PANIC UINT32_C(1)

typedef enum { REAPER_UV1_I, REAPER_UV1_BOOL, REAPER_UV1_UNIT } ReaperUv1TypeKind;
typedef struct { uint32_t id; ReaperUv1TypeKind kind; uint8_t width, is_signed; } ReaperUv1Type;
typedef struct { uint32_t id; uint32_t type_id; } ReaperUv1Value;
typedef struct { uint32_t id; uint64_t byte_length; } ReaperUv1Source;
typedef struct { uint32_t source_id; uint64_t start, end; } ReaperUv1Span;

typedef enum {
    REAPER_UV1_CONST_INT, REAPER_UV1_CONST_BOOL,
    REAPER_UV1_COPY, REAPER_UV1_ADD_CHECKED
} ReaperUv1Opcode;
typedef struct {
    uint32_t id;
    ReaperUv1Opcode opcode;
    ReaperUv1Value result;
    uint32_t operands[2];
    uint8_t operand_count;
    int64_t integer;
    uint8_t boolean;
    uint32_t effects;
    ReaperUv1Span span;
} ReaperUv1Instruction;

typedef struct { uint32_t target; uint32_t args[REAPER_UNIVERSUM_IR_V1_MAX_BLOCK_ARGS]; size_t arg_count; } ReaperUv1Edge;
typedef enum { REAPER_UV1_RETURN, REAPER_UV1_BRANCH, REAPER_UV1_COND, REAPER_UV1_UNREACHABLE } ReaperUv1TermKind;
typedef struct {
    ReaperUv1TermKind kind;
    uint32_t value;
    ReaperUv1Edge edges[2];
    size_t edge_count;
    uint32_t effects;
    ReaperUv1Span span;
} ReaperUv1Terminator;
typedef struct {
    uint32_t id;
    const ReaperUv1Value *params; size_t param_count;
    const ReaperUv1Instruction *instructions; size_t instruction_count;
    ReaperUv1Terminator term;
} ReaperUv1Block;
typedef struct {
    uint32_t id, entry_block, result_type, effects;
    const ReaperUv1Block *blocks; size_t block_count;
} ReaperUv1Function;
typedef struct {
    const ReaperUv1Type *types; size_t type_count;
    const ReaperUv1Source *sources; size_t source_count;
    const ReaperUv1Function *functions; size_t function_count;
    const uint32_t *entry_points; size_t entry_point_count;
    uint32_t effects;
} ReaperUv1Module;

typedef enum {
    REAPER_UV1_OK = 0, REAPER_UV1_ARGUMENT, REAPER_UV1_CAPACITY,
    REAPER_UV1_TYPE, REAPER_UV1_SOURCE, REAPER_UV1_EFFECT,
    REAPER_UV1_FUNCTION, REAPER_UV1_BLOCK, REAPER_UV1_CFG,
    REAPER_UV1_DOMINANCE, REAPER_UV1_VALUE, REAPER_UV1_OPCODE,
    REAPER_UV1_TERMINATOR, REAPER_UV1_EDGE, REAPER_UV1_ENTRY
} ReaperUv1ErrorCode;
typedef struct {
    ReaperUv1ErrorCode code;
    size_t function_index, block_index, item_index;
    char message[160];
} ReaperUv1Error;
typedef struct {
    uint32_t id, type_id, block_id;
    size_t position;
} ReaperUv1Definition;
typedef struct {
    ReaperCfgDominanceWorkspace dominance;
    ReaperCfgBlock blocks[REAPER_UNIVERSUM_IR_V1_MAX_BLOCKS];
    uint32_t successors[REAPER_UNIVERSUM_IR_V1_MAX_BLOCKS * 2u];
    ReaperUv1Definition *definitions; size_t definition_capacity;
    uint32_t *instruction_ids; size_t instruction_capacity;
} ReaperUv1Workspace;

void reaper_universum_ir_v1_workspace_init(
    ReaperUv1Workspace *workspace,
    ReaperUv1Definition *definitions, size_t definition_capacity,
    uint32_t *instruction_ids, size_t instruction_capacity,
    uint8_t *reachable, uint8_t *dominators, uint8_t *scratch,
    size_t *stack, size_t block_capacity, size_t matrix_capacity, size_t stack_capacity
);
int reaper_universum_ir_v1_verify(
    const ReaperUv1Module *module, ReaperUv1Workspace *workspace, ReaperUv1Error *error
);
const char *reaper_universum_ir_v1_error_name(ReaperUv1ErrorCode code);

#ifdef __cplusplus
}
#endif
#endif
