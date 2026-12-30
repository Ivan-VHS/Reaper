#ifndef REAPER_RPR_CORE_H
#define REAPER_RPR_CORE_H

/*
 * Public aggregation header for the native Reaper core foundation.
 *
 * The facade links existing C17 subsystems; it does not imply that a complete
 * interpreter or a self-hosted build/test DSL is already available.
 */
#include "reaper/ast.h"
#include "reaper/compiler_pipeline.h"
#include "reaper/compiler_runtime.h"
#include "reaper/facade.h"
#include "reaper/memory.h"
#include "reaper/strict_types_v1.h"
#include "reaper/typed_ir.h"
#include "reaper/typed_ir_v2.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RPR_CORE_ABI_VERSION UINT32_C(1)

#define RPR_CORE_CAP_BOUNDED_MEMORY_ARENAS       (UINT64_C(1) << 0)
#define RPR_CORE_CAP_TYPED_IR_V1_VERIFY          (UINT64_C(1) << 1)
#define RPR_CORE_CAP_TYPED_IR_V2_VERIFY          (UINT64_C(1) << 2)
#define RPR_CORE_CAP_NATIVE_EXPRESSION_EMISSION  (UINT64_C(1) << 3)
#define RPR_CORE_CAP_SINGLE_FACADE_ENTRYPOINT    (UINT64_C(1) << 4)

typedef enum {
    RPR_CORE_OK = 0,
    RPR_CORE_INVALID_ARGUMENT
} RprCoreStatus;

/*
 * Compile-time inventory of the native subsystems linked by librpr_core.
 * Capability bits describe available APIs, not complete language features:
 * in particular, expression source emission is not a general interpreter.
 */
typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t capabilities;
} RprCoreInfo;

/*
 * Returns the v1 core inventory. On invalid input no memory is accessed and
 * RPR_CORE_INVALID_ARGUMENT is returned.
 */
RprCoreStatus rpr_core_query_info(RprCoreInfo *out_info);

#ifdef __cplusplus
}
#endif

#endif
