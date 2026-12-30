#ifndef REAPER_DABI64_LIR_H
#define REAPER_DABI64_LIR_H

#include "reaper/dabi64_runtime.h"
#include "reaper/lir.h"

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_DABI_LIR_VERSION UINT32_C(1)
#define REAPER_DABI_LIR_MAX_FUNCTIONS UINT32_C(4096)
#define REAPER_DABI_LIR_MAX_INSTRUCTIONS UINT64_C(1048576)
#define REAPER_DABI_LIR_MAX_ARGUMENTS UINT32_C(256)
#define REAPER_DABI_LIR_MAX_SLOTS UINT64_C(65536)
#define REAPER_DABI_LIR_MAX_TEXT_BYTES UINT64_C(1048576)
#define REAPER_DABI_LIR_DEFAULT_STEP_LIMIT UINT64_C(1000000)
#define REAPER_DABI_LIR_DEFAULT_CALL_DEPTH UINT32_C(64)
#define REAPER_DABI_LIR_BUILTIN_FLAG (UINT64_C(1) << 63)

typedef enum ReaperDabiLirOpcode {
    REAPER_DABI_LIR_INVALID = 0,
    REAPER_DABI_LIR_CONST,
    REAPER_DABI_LIR_FUNCTION_REF,
    REAPER_DABI_LIR_BUILTIN_REF,
    REAPER_DABI_LIR_LOAD_SLOT,
    REAPER_DABI_LIR_STORE_SLOT,
    REAPER_DABI_LIR_UNARY,
    REAPER_DABI_LIR_BINARY,
    REAPER_DABI_LIR_LIST,
    REAPER_DABI_LIR_INDEX,
    REAPER_DABI_LIR_CALL,
    REAPER_DABI_LIR_EMIT,
    REAPER_DABI_LIR_DROP,
    REAPER_DABI_LIR_ITER_INIT,
    REAPER_DABI_LIR_ITER_NEXT,
    REAPER_DABI_LIR_ITER_CURRENT,
    REAPER_DABI_LIR_JUMP,
    REAPER_DABI_LIR_BRANCH,
    REAPER_DABI_LIR_RETURN
} ReaperDabiLirOpcode;

typedef enum ReaperDabiLirBuiltin {
    REAPER_DABI_LIR_BUILTIN_INVALID = 0,
    REAPER_DABI_LIR_BUILTIN_RANGE,
    REAPER_DABI_LIR_BUILTIN_SIZE,
    REAPER_DABI_LIR_BUILTIN_LEN,
    REAPER_DABI_LIR_BUILTIN_TEXT,
    REAPER_DABI_LIR_BUILTIN_TO_STR,
    REAPER_DABI_LIR_BUILTIN_PUSH,
    REAPER_DABI_LIR_BUILTIN_CONCAT,
    REAPER_DABI_LIR_BUILTIN_EXTEND,
    REAPER_DABI_LIR_BUILTIN_FIRST,
    REAPER_DABI_LIR_BUILTIN_REST,
    REAPER_DABI_LIR_BUILTIN_SUM,
    REAPER_DABI_LIR_BUILTIN_MAP,
    REAPER_DABI_LIR_BUILTIN_KEEP,
    REAPER_DABI_LIR_BUILTIN_FILTER,
    REAPER_DABI_LIR_BUILTIN_FOLD,
    REAPER_DABI_LIR_BUILTIN_REDUCE
} ReaperDabiLirBuiltin;

typedef struct ReaperDabiLirInstruction {
    ReaperDabiLirOpcode opcode;
    uint32_t function_id;
    uint32_t builtin_id;
    uint32_t type_id;
    uint64_t destination;
    uint64_t left;
    uint64_t right;
    uint64_t slot_id;
    uint64_t operand_offset;
    uint64_t operand_count;
    uint64_t target_true;
    uint64_t target_false;
    const char *text;
    uint64_t text_length;
} ReaperDabiLirInstruction;

typedef struct ReaperDabiLirFunction {
    const char *name;
    uint64_t entry_pc;
    uint64_t first_pc;
    uint64_t instruction_count;
    uint64_t vreg_count;
    uint64_t local_count;
    uint64_t parameter_offset;
    uint64_t parameter_count;
} ReaperDabiLirFunction;

/*
 * Owned, target-independent DABI64 runtime module produced from verified LIR.
 * The instruction stream and copied text/operand tables remain valid until
 * reaper_dabi_lir_program_free is called.
 */
typedef struct ReaperDabiLirProgram {
    uint32_t version;
    uint32_t entry_function;
    uint32_t call_depth_limit;
    uint64_t step_limit;
    ReaperDabiLirInstruction *instructions;
    uint64_t instruction_count;
    ReaperDabiLirFunction *functions;
    uint64_t function_count;
    uint64_t *operands;
    uint64_t operand_count;
    uint64_t *parameter_slots;
    uint64_t parameter_count;
    char **owned_text;
    uint64_t owned_text_count;
} ReaperDabiLirProgram;

typedef struct ReaperDabiLirError {
    uint64_t instruction_index;
    uint32_t function_id;
    ReaperDabiStatus status;
    char message[192];
} ReaperDabiLirError;

/* Lower the complete verified HIR/MIR/LIR control-flow model to DABI64. */
ReaperDabiStatus reaper_dabi_lower_lir(
    const ReaperLirModule *module,
    uint64_t step_limit,
    uint32_t call_depth_limit,
    ReaperDabiLirProgram *program_out,
    ReaperDabiLirError *error
);

ReaperDabiStatus reaper_dabi_lir_program_verify(
    const ReaperDabiLirProgram *program,
    ReaperDabiLirError *error
);

/* Execute dak_main. Each function owns a bounded value frame; returned
 * values are copied before callee cleanup, and every frame is dropped on all
 * normal and exceptional exits. */
ReaperDabiStatus reaper_dabi_lir_program_execute(
    ReaperDabiRuntime *runtime,
    const ReaperDabiLirProgram *program,
    ReaperDabiValue *result,
    ReaperDabiLirError *error
);

void reaper_dabi_lir_program_free(ReaperDabiLirProgram *program);
const char *reaper_dabi_lir_opcode_name(ReaperDabiLirOpcode opcode);
const char *reaper_dabi_lir_builtin_name(uint32_t builtin_id);

#ifdef __cplusplus
}
#endif

#endif
