#ifndef REAPER_PRISM_RUNTIME_H
#define REAPER_PRISM_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_PRISM_RUNTIME_ABI_VERSION 1U
#define REAPER_PRISM_MAX_STEPS 256U
#define REAPER_PRISM_MAX_CAPABILITIES 256U
#define REAPER_PRISM_MAX_CHECKPOINT_BYTES ((size_t)1048576U)
#define REAPER_PRISM_MAX_IDENTIFIER_BYTES 128U

typedef enum {
    REAPER_PRISM_OK = 0,
    REAPER_PRISM_INVALID_ARGUMENT,
    REAPER_PRISM_ABI_MISMATCH,
    REAPER_PRISM_LIMIT_EXCEEDED,
    REAPER_PRISM_INVALID_IDENTIFIER,
    REAPER_PRISM_DUPLICATE_CAPABILITY,
    REAPER_PRISM_CAPABILITY_NOT_FOUND,
    REAPER_PRISM_CHECKPOINT_FAILED,
    REAPER_PRISM_STEP_FAILED,
    REAPER_PRISM_INVARIANT_FAILED,
    REAPER_PRISM_ROLLBACK_FAILED,
    REAPER_PRISM_TRACE_REQUIRED
} reaper_prism_status_t;

typedef enum {
    REAPER_PRISM_INVARIANT_NON_DESTRUCTIVE = UINT32_C(1) << 0,
    REAPER_PRISM_INVARIANT_DETERMINISTIC_ORDER = UINT32_C(1) << 1,
    REAPER_PRISM_INVARIANT_TRACEABLE_STEPS = UINT32_C(1) << 2,
    REAPER_PRISM_INVARIANT_VERIFY_EACH_STEP = UINT32_C(1) << 3
} reaper_prism_invariant_t;

typedef int (*reaper_prism_apply_fn)(void *context, void *user_data);
typedef int (*reaper_prism_capture_fn)(
    void *context,
    uint8_t *buffer,
    size_t capacity,
    size_t *written
);
typedef int (*reaper_prism_restore_fn)(
    void *context,
    const uint8_t *snapshot,
    size_t length
);
typedef int (*reaper_prism_verify_fn)(
    void *context,
    const uint8_t *baseline,
    size_t length
);
typedef void (*reaper_prism_trace_fn)(
    void *context,
    const char *capability_id,
    size_t step_index,
    reaper_prism_status_t status,
    uint32_t used_fallback
);

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    const char *id;
    reaper_prism_apply_fn apply;
    reaper_prism_apply_fn fallback;
    void *user_data;
} reaper_prism_capability_v1_t;

/* Osnova owns the checkpoint, invariant checks and recovery boundary.
 * The checkpoint buffer is caller-owned and is never retained by this API. */
typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    uint32_t invariant_flags;
    size_t max_steps;
    uint8_t *checkpoint_buffer;
    size_t checkpoint_capacity;
    /* Required when any selected capability has a fallback. */
    uint8_t *step_buffer;
    size_t step_capacity;
    reaper_prism_capture_fn capture;
    reaper_prism_restore_fn restore;
    reaper_prism_verify_fn verify;
    reaper_prism_trace_fn trace;
} reaper_prism_osnova_v1_t;

/* Vtoraya owns the named capability supply. Capability storage and callback
 * user_data remain caller-owned for the duration of execute_v1. */
typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    const reaper_prism_capability_v1_t *capabilities;
    size_t capability_count;
} reaper_prism_vtoraya_v1_t;

/* The plan binds both anchors and lists capability IDs in execution order. */
typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    const reaper_prism_osnova_v1_t *osnova;
    const reaper_prism_vtoraya_v1_t *vtoraya;
    const char *const *ordered_capabilities;
    size_t ordered_capability_count;
} reaper_prism_plan_v1_t;

typedef struct {
    uint32_t struct_size;
    uint32_t abi_version;
    reaper_prism_status_t status;
    size_t completed_steps;
    size_t failed_step_index;
    size_t used_fallback_count;
    uint32_t rolled_back;
} reaper_prism_result_v1_t;

/* Execute a bounded deterministic plan. A failed step or invariant check
 * restores the Osnova checkpoint. No allocation, logging or hidden ownership
 * transfer occurs. Return value equals result->status. */
reaper_prism_status_t reaper_prism_execute_v1(
    const reaper_prism_plan_v1_t *plan,
    void *context,
    reaper_prism_result_v1_t *result
);

const char *reaper_prism_status_name(reaper_prism_status_t status);

#ifdef __cplusplus
}
#endif

#endif
