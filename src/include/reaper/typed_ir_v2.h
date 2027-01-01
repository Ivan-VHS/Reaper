#ifndef REAPER_TYPED_IR_V2_H
#define REAPER_TYPED_IR_V2_H

#include "reaper/typed_ir.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Additive semantic-contract layer over verified Typed IR v1. */
#define REAPER_TIR_V2_VERSION UINT32_C(2)
#define REAPER_TIR_V2_NO_REGION UINT32_C(0)

typedef enum {
    REAPER_TIR_V2_ERROR_NONE = 0,
    REAPER_TIR_V2_ERROR_VERSION,
    REAPER_TIR_V2_ERROR_BASE_IR,
    REAPER_TIR_V2_ERROR_MODULE_POLICY,
    REAPER_TIR_V2_ERROR_VALUE_CONTRACT,
    REAPER_TIR_V2_ERROR_FUNCTION_CONTRACT,
    REAPER_TIR_V2_ERROR_EFFECT,
    REAPER_TIR_V2_ERROR_CAPABILITY,
    REAPER_TIR_V2_ERROR_OWNERSHIP
} ReaperTypedIrV2ErrorCode;

typedef enum {
    REAPER_TIR_V2_OWNERSHIP_INVALID = 0,
    REAPER_TIR_V2_OWNERSHIP_TRIVIAL,
    REAPER_TIR_V2_OWNERSHIP_OWNED,
    REAPER_TIR_V2_OWNERSHIP_SHARED_BORROW,
    REAPER_TIR_V2_OWNERSHIP_MUT_BORROW,
    REAPER_TIR_V2_OWNERSHIP_STATIC
} ReaperTypedIrV2Ownership;

/* Observable effects and granted capabilities are distinct contracts. */
#define REAPER_TIR_V2_EFFECT_ALLOC       (UINT64_C(1) << 0)
#define REAPER_TIR_V2_EFFECT_PANIC       (UINT64_C(1) << 1)
#define REAPER_TIR_V2_EFFECT_IO          (UINT64_C(1) << 2)
#define REAPER_TIR_V2_EFFECT_FS_READ     (UINT64_C(1) << 3)
#define REAPER_TIR_V2_EFFECT_FS_WRITE    (UINT64_C(1) << 4)
#define REAPER_TIR_V2_EFFECT_NETWORK     (UINT64_C(1) << 5)
#define REAPER_TIR_V2_EFFECT_PROCESS     (UINT64_C(1) << 6)
#define REAPER_TIR_V2_EFFECT_ENV_READ    (UINT64_C(1) << 7)
#define REAPER_TIR_V2_EFFECT_CLOCK       (UINT64_C(1) << 8)
#define REAPER_TIR_V2_EFFECT_RANDOM      (UINT64_C(1) << 9)
#define REAPER_TIR_V2_EFFECT_DB_READ     (UINT64_C(1) << 10)
#define REAPER_TIR_V2_EFFECT_DB_WRITE    (UINT64_C(1) << 11)
#define REAPER_TIR_V2_EFFECT_UNSAFE      (UINT64_C(1) << 12)
#define REAPER_TIR_V2_EFFECT_FFI         (UINT64_C(1) << 13)
#define REAPER_TIR_V2_EFFECT_MMIO        (UINT64_C(1) << 14)
#define REAPER_TIR_V2_EFFECT_DMA         (UINT64_C(1) << 15)
#define REAPER_TIR_V2_EFFECT_SPAWN       (UINT64_C(1) << 16)
#define REAPER_TIR_V2_EFFECT_MESSAGE     (UINT64_C(1) << 17)
#define REAPER_TIR_V2_EFFECT_BLOCKING    (UINT64_C(1) << 18)
#define REAPER_TIR_V2_EFFECT_GPU         (UINT64_C(1) << 19)
#define REAPER_TIR_V2_EFFECT_TASK        (UINT64_C(1) << 20)
#define REAPER_TIR_V2_EFFECT_ALL         ((UINT64_C(1) << 21) - UINT64_C(1))

#define REAPER_TIR_V2_CAP_ALLOC          (UINT64_C(1) << 0)
#define REAPER_TIR_V2_CAP_PANIC          (UINT64_C(1) << 1)
#define REAPER_TIR_V2_CAP_IO             (UINT64_C(1) << 2)
#define REAPER_TIR_V2_CAP_FS_READ        (UINT64_C(1) << 3)
#define REAPER_TIR_V2_CAP_FS_WRITE       (UINT64_C(1) << 4)
#define REAPER_TIR_V2_CAP_NETWORK        (UINT64_C(1) << 5)
#define REAPER_TIR_V2_CAP_PROCESS        (UINT64_C(1) << 6)
#define REAPER_TIR_V2_CAP_ENV_READ       (UINT64_C(1) << 7)
#define REAPER_TIR_V2_CAP_CLOCK          (UINT64_C(1) << 8)
#define REAPER_TIR_V2_CAP_RANDOM         (UINT64_C(1) << 9)
#define REAPER_TIR_V2_CAP_DB_READ        (UINT64_C(1) << 10)
#define REAPER_TIR_V2_CAP_DB_WRITE       (UINT64_C(1) << 11)
#define REAPER_TIR_V2_CAP_UNSAFE         (UINT64_C(1) << 12)
#define REAPER_TIR_V2_CAP_FFI            (UINT64_C(1) << 13)
#define REAPER_TIR_V2_CAP_MMIO           (UINT64_C(1) << 14)
#define REAPER_TIR_V2_CAP_DMA            (UINT64_C(1) << 15)
#define REAPER_TIR_V2_CAP_SCHEDULER      (UINT64_C(1) << 16)
#define REAPER_TIR_V2_CAP_MESSAGE        (UINT64_C(1) << 17)
#define REAPER_TIR_V2_CAP_BLOCKING       (UINT64_C(1) << 18)
#define REAPER_TIR_V2_CAP_GPU            (UINT64_C(1) << 19)
#define REAPER_TIR_V2_CAP_ALL            ((UINT64_C(1) << 20) - UINT64_C(1))

enum {
    REAPER_TIR_V2_FUNCTION_PURE       = UINT32_C(1) << 0,
    REAPER_TIR_V2_FUNCTION_ASYNC      = UINT32_C(1) << 1,
    REAPER_TIR_V2_FUNCTION_ACTOR      = UINT32_C(1) << 2,
    REAPER_TIR_V2_FUNCTION_UNSAFE     = UINT32_C(1) << 3,
    REAPER_TIR_V2_FUNCTION_FFI        = UINT32_C(1) << 4,
    REAPER_TIR_V2_FUNCTION_NO_PANIC   = UINT32_C(1) << 5,
    REAPER_TIR_V2_FUNCTION_REALTIME   = UINT32_C(1) << 6
};

typedef struct {
    uint32_t value_id;
    ReaperTypedIrV2Ownership ownership;
    uint32_t region_id;
    uint64_t observed_effects;
    uint64_t required_capabilities;
} ReaperTypedIrV2ValueContract;

typedef struct {
    uint32_t function_id;
    uint64_t declared_effects;
    uint64_t required_capabilities;
    uint32_t flags;
} ReaperTypedIrV2FunctionContract;

typedef struct {
    uint32_t version;
    const ReaperTypedIrModule *base;
    uint64_t permitted_effects;
    uint64_t granted_capabilities;
    const ReaperTypedIrV2ValueContract *values;
    size_t value_count;
    const ReaperTypedIrV2FunctionContract *functions;
    size_t function_count;
} ReaperTypedIrV2Module;

typedef struct {
    ReaperTypedIrV2ErrorCode code;
    size_t item_index;
    char message[192];
} ReaperTypedIrV2Error;

/*
 * Verify the v1 base first, then validate v2 ownership/region, function-effect
 * and capability contracts. This checks metadata consistency, not a complete
 * borrow checker. Move/drop transitions and path-sensitive borrow analysis
 * require additional v2 producer operations and a later compiler pass.
 */
int reaper_typed_ir_v2_verify(
    const ReaperTypedIrV2Module *module,
    ReaperTypedIrV2Error *error
);

const char *reaper_typed_ir_v2_error_name(ReaperTypedIrV2ErrorCode code);
const char *reaper_typed_ir_v2_ownership_name(ReaperTypedIrV2Ownership ownership);

#ifdef __cplusplus
}
#endif

#endif
