#ifndef REAPER_INTRINSICS_H
#define REAPER_INTRINSICS_H

#include "reaper/system.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_INTRINSIC_ABI_VERSION 1U
#define REAPER_INTRINSIC_CATALOG_COUNT 66U

#define REAPER_INTRINSIC_TARGET_HOSTED       (UINT32_C(1) << 0)
#define REAPER_INTRINSIC_TARGET_FREESTANDING (UINT32_C(1) << 1)
#define REAPER_INTRINSIC_TARGET_KERNEL       (UINT32_C(1) << 2)
#define REAPER_INTRINSIC_TARGET_WASM32       (UINT32_C(1) << 3)
#define REAPER_INTRINSIC_TARGET_ALL (REAPER_INTRINSIC_TARGET_HOSTED | \
                                     REAPER_INTRINSIC_TARGET_FREESTANDING | \
                                     REAPER_INTRINSIC_TARGET_KERNEL | \
                                     REAPER_INTRINSIC_TARGET_WASM32)

#define REAPER_INTRINSIC_EFFECT_ALLOCATE   (UINT64_C(1) << 0)
#define REAPER_INTRINSIC_EFFECT_MEMORY_READ (UINT64_C(1) << 1)
#define REAPER_INTRINSIC_EFFECT_MEMORY_WRITE (UINT64_C(1) << 2)
#define REAPER_INTRINSIC_EFFECT_UNSAFE     (UINT64_C(1) << 3)
#define REAPER_INTRINSIC_EFFECT_IO         (UINT64_C(1) << 4)
#define REAPER_INTRINSIC_EFFECT_PROCESS    (UINT64_C(1) << 5)
#define REAPER_INTRINSIC_EFFECT_CLOCK      (UINT64_C(1) << 6)
#define REAPER_INTRINSIC_EFFECT_THREAD     (UINT64_C(1) << 7)
#define REAPER_INTRINSIC_EFFECT_SYNC       (UINT64_C(1) << 8)
#define REAPER_INTRINSIC_EFFECT_ATOMIC     (UINT64_C(1) << 9)
#define REAPER_INTRINSIC_EFFECT_CHANNEL    (UINT64_C(1) << 10)
#define REAPER_INTRINSIC_EFFECT_SUSPEND    (UINT64_C(1) << 11)
#define REAPER_INTRINSIC_EFFECT_PANIC      (UINT64_C(1) << 12)
#define REAPER_INTRINSIC_EFFECT_REFLECT    (UINT64_C(1) << 13)
#define REAPER_INTRINSIC_EFFECT_SERIALIZE  (UINT64_C(1) << 14)
#define REAPER_INTRINSIC_EFFECT_DEBUG      (UINT64_C(1) << 15)
#define REAPER_INTRINSIC_EFFECT_META       (UINT64_C(1) << 16)

#define REAPER_INTRINSIC_CAP_MEMORY_ALLOC   (UINT64_C(1) << 0)
#define REAPER_INTRINSIC_CAP_MEMORY_ACCESS  (UINT64_C(1) << 1)
#define REAPER_INTRINSIC_CAP_MEMORY_UNSAFE  (UINT64_C(1) << 2)
#define REAPER_INTRINSIC_CAP_MMAP           (UINT64_C(1) << 3)
#define REAPER_INTRINSIC_CAP_DEVICE_CONTROL (UINT64_C(1) << 4)
#define REAPER_INTRINSIC_CAP_FS_HANDLE      (UINT64_C(1) << 5)
#define REAPER_INTRINSIC_CAP_FS_READ        (UINT64_C(1) << 6)
#define REAPER_INTRINSIC_CAP_FS_WRITE       (UINT64_C(1) << 7)
#define REAPER_INTRINSIC_CAP_PROCESS_CONTROL (UINT64_C(1) << 8)
#define REAPER_INTRINSIC_CAP_PROCESS_INSPECT (UINT64_C(1) << 9)
#define REAPER_INTRINSIC_CAP_CLOCK          (UINT64_C(1) << 10)
#define REAPER_INTRINSIC_CAP_THREAD_CONTROL (UINT64_C(1) << 11)
#define REAPER_INTRINSIC_CAP_SYNC           (UINT64_C(1) << 12)
#define REAPER_INTRINSIC_CAP_ATOMIC         (UINT64_C(1) << 13)
#define REAPER_INTRINSIC_CAP_CHANNEL        (UINT64_C(1) << 14)
#define REAPER_INTRINSIC_CAP_REFLECT        (UINT64_C(1) << 15)
#define REAPER_INTRINSIC_CAP_SERIALIZE      (UINT64_C(1) << 16)
#define REAPER_INTRINSIC_CAP_DEBUG          (UINT64_C(1) << 17)

#define REAPER_INTRINSIC_FLAG_UNSAFE          (UINT32_C(1) << 0)
#define REAPER_INTRINSIC_FLAG_MAY_BLOCK       (UINT32_C(1) << 1)
#define REAPER_INTRINSIC_FLAG_COMPTIME        (UINT32_C(1) << 2)
#define REAPER_INTRINSIC_FLAG_SIDE_EFFECT     (UINT32_C(1) << 3)
#define REAPER_INTRINSIC_FLAG_ALLOCATES       (UINT32_C(1) << 4)
#define REAPER_INTRINSIC_FLAG_HOST_BOUNDARY   (UINT32_C(1) << 5)
#define REAPER_INTRINSIC_FLAG_REQUIRES_LAYOUT (UINT32_C(1) << 6)

typedef enum {
    REAPER_INTRINSIC_DOMAIN_INVALID = 0,
    REAPER_INTRINSIC_DOMAIN_MEMORY,
    REAPER_INTRINSIC_DOMAIN_CONTROL,
    REAPER_INTRINSIC_DOMAIN_IO,
    REAPER_INTRINSIC_DOMAIN_CONCURRENCY,
    REAPER_INTRINSIC_DOMAIN_META,
    REAPER_INTRINSIC_DOMAIN_PRESENTATION
} ReaperIntrinsicDomain;

typedef enum {
    REAPER_INTRINSIC_BACKEND_INVALID = 0,
    REAPER_INTRINSIC_BACKEND_COMPILER,
    REAPER_INTRINSIC_BACKEND_CANONICAL_IR,
    REAPER_INTRINSIC_BACKEND_PYTYLIKI,
    REAPER_INTRINSIC_BACKEND_SYSTEM_HOST,
    REAPER_INTRINSIC_BACKEND_PLATFORM_ADAPTER,
    REAPER_INTRINSIC_BACKEND_CONCURRENCY_RUNTIME,
    REAPER_INTRINSIC_BACKEND_SERIALIZER,
    REAPER_INTRINSIC_BACKEND_OPTIMIZER,
    REAPER_INTRINSIC_BACKEND_RUNTIME
} ReaperIntrinsicBackend;

typedef enum {
    REAPER_INTRINSIC_STATUS_INVALID = 0,
    REAPER_INTRINSIC_STATUS_COMPTIME_CONTRACT,
    REAPER_INTRINSIC_STATUS_IR_LOWERING_DEFINED,
    REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE,
    REAPER_INTRINSIC_STATUS_ADAPTER_REQUIRED,
    REAPER_INTRINSIC_STATUS_NOT_IMPLEMENTED,
    REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME
} ReaperIntrinsicStatus;

typedef enum {
    REAPER_INTRINSIC_OK = 0,
    REAPER_INTRINSIC_INVALID_ARGUMENT = -1,
    REAPER_INTRINSIC_NOT_FOUND = -2,
    REAPER_INTRINSIC_VALUE_ARITY = -3,
    REAPER_INTRINSIC_TYPE_ARITY = -4,
    REAPER_INTRINSIC_TARGET_DENIED = -5,
    REAPER_INTRINSIC_EFFECT_DENIED = -6,
    REAPER_INTRINSIC_CAPABILITY_DENIED = -7,
    REAPER_INTRINSIC_HOST_FAILURE = -8,
    REAPER_INTRINSIC_NOT_EXECUTABLE = -9
} ReaperIntrinsicResult;

typedef enum {
    REAPER_INTRINSIC_MEM_ALLOC = 1,
    REAPER_INTRINSIC_MEM_FREE,
    REAPER_INTRINSIC_MEM_COPY,
    REAPER_INTRINSIC_MEM_MOVE,
    REAPER_INTRINSIC_MEM_ZERO,
    REAPER_INTRINSIC_MEM_ALIGN,
    REAPER_INTRINSIC_TYPE_SIZEOF,
    REAPER_INTRINSIC_TYPE_OFFSETOF,
    REAPER_INTRINSIC_UNSAFE_CAST,
    REAPER_INTRINSIC_VALUE_INIT,
    REAPER_INTRINSIC_FLOW_BRANCH,
    REAPER_INTRINSIC_FLOW_LOOP,
    REAPER_INTRINSIC_FLOW_JUMP,
    REAPER_INTRINSIC_FLOW_CALL,
    REAPER_INTRINSIC_FLOW_RETURN,
    REAPER_INTRINSIC_FLOW_MATCH,
    REAPER_INTRINSIC_FLOW_SWITCH,
    REAPER_INTRINSIC_FLOW_AWAIT,
    REAPER_INTRINSIC_FLOW_YIELD,
    REAPER_INTRINSIC_FLOW_PANIC,
    REAPER_INTRINSIC_IO_OPEN,
    REAPER_INTRINSIC_IO_READ,
    REAPER_INTRINSIC_IO_WRITE,
    REAPER_INTRINSIC_IO_CLOSE,
    REAPER_INTRINSIC_MEM_MMAP,
    REAPER_INTRINSIC_DEVICE_IOCTL,
    REAPER_INTRINSIC_PROCESS_SPAWN,
    REAPER_INTRINSIC_PROCESS_WAIT,
    REAPER_INTRINSIC_PROCESS_SIGNAL,
    REAPER_INTRINSIC_CLOCK_NOW,
    REAPER_INTRINSIC_THREAD_CREATE,
    REAPER_INTRINSIC_MUTEX_LOCK,
    REAPER_INTRINSIC_MUTEX_UNLOCK,
    REAPER_INTRINSIC_ATOMIC_LOAD,
    REAPER_INTRINSIC_ATOMIC_STORE,
    REAPER_INTRINSIC_ATOMIC_COMPARE_SWAP,
    REAPER_INTRINSIC_CHANNEL_SEND,
    REAPER_INTRINSIC_CHANNEL_RECEIVE,
    REAPER_INTRINSIC_BARRIER_WAIT,
    REAPER_INTRINSIC_THREAD_SLEEP,
    REAPER_INTRINSIC_META_TYPE_NAME,
    REAPER_INTRINSIC_META_HAS_FIELD,
    REAPER_INTRINSIC_META_COMPILE_TIME_ASSERT,
    REAPER_INTRINSIC_META_MACRO_EXPAND,
    REAPER_INTRINSIC_META_REFLECT,
    REAPER_INTRINSIC_META_SERIALIZE,
    REAPER_INTRINSIC_META_DESERIALIZE,
    REAPER_INTRINSIC_META_HASH,
    REAPER_INTRINSIC_DEBUG_TRACE,
    REAPER_INTRINSIC_OPT_INLINE_HINT,
    REAPER_INTRINSIC_VOLT15_EXECUTE,
    REAPER_INTRINSIC_CONSTRUCT_LATCH_GATE,
    REAPER_INTRINSIC_CONSTRUCT_WEAVE_BUS,
    REAPER_INTRINSIC_CONSTRUCT_SHARD_RING,
    REAPER_INTRINSIC_CONSTRUCT_PULSE_CLOCK,
    REAPER_INTRINSIC_CONSTRUCT_LENS_MASK,
    REAPER_INTRINSIC_CONSTRUCT_VAULT_SLOT,
    REAPER_INTRINSIC_CONSTRUCT_MESH_GRID,
    REAPER_INTRINSIC_CONSTRUCT_COIL_QUEUE,
    REAPER_INTRINSIC_CONSTRUCT_PRISM_TOKEN,
    REAPER_INTRINSIC_CONSTRUCT_FORK_GUARD,
    REAPER_INTRINSIC_CONSTRUCT_DRIFT_CLAMP,
    REAPER_INTRINSIC_CONSTRUCT_TAPE_FRAME,
    REAPER_INTRINSIC_CONSTRUCT_FLUX_BRIDGE,
    REAPER_INTRINSIC_CONSTRUCT_SNAP_RULER,
    REAPER_INTRINSIC_CONSTRUCT_VOID_SINK
} ReaperIntrinsicId;

typedef struct {
    ReaperIntrinsicId id;
    const char *name;
    const char *signature;
    ReaperIntrinsicDomain domain;
    uint8_t min_value_arguments;
    uint8_t max_value_arguments;
    uint8_t min_type_arguments;
    uint8_t max_type_arguments;
    uint32_t target_mask;
    uint64_t required_effects;
    uint64_t required_capabilities;
    ReaperIntrinsicBackend backend;
    ReaperIntrinsicStatus status;
    ReaperSystemOperation host_operation;
    const char *lowering;
    uint32_t flags;
} ReaperIntrinsicInfo;

typedef struct {
    const char *name;
    size_t value_argument_count;
    size_t type_argument_count;
    uint32_t target;
    uint64_t available_effects;
    uint64_t granted_capabilities;
} ReaperIntrinsicRequest;

typedef struct {
    ReaperIntrinsicResult code;
    char intrinsic[64];
    char message[160];
} ReaperIntrinsicError;

typedef struct {
    const ReaperIntrinsicInfo *intrinsic;
    uint32_t target;
    uint64_t required_effects;
    uint64_t required_capabilities;
    ReaperSystemOperation host_operation;
    ReaperIntrinsicBackend backend;
    ReaperIntrinsicStatus status;
    const char *lowering;
} ReaperIntrinsicPlan;

/* Stable catalogue access. IDs are append-only within ABI v1. */
size_t reaper_intrinsic_count(void);
const ReaperIntrinsicInfo *reaper_intrinsic_at(size_t index);
const ReaperIntrinsicInfo *reaper_intrinsic_find(const char *name);
const ReaperIntrinsicInfo *reaper_intrinsic_find_id(ReaperIntrinsicId id);

/*
 * Resolve and validate a backend request. This produces a lowering plan; it
 * does not execute the operation or claim that the source frontend emits it.
 * Exactly one target bit must be selected.
 */
ReaperIntrinsicResult reaper_intrinsic_resolve(
    const ReaperIntrinsicRequest *request,
    ReaperIntrinsicPlan *plan,
    ReaperIntrinsicError *error
);


/* Resolve, authorize and invoke an existing ReaperSystemHost operation.
 * This is a bounded host-ABI bridge, not a raw syscall or target code emitter.
 * Intrinsic effects/capabilities and the host ABI capability are checked
 * independently. output_size is cleared before any failure is returned.
 */
ReaperIntrinsicResult reaper_intrinsic_invoke_host(
    const ReaperIntrinsicRequest *request,
    const ReaperSystemHost *host,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size,
    ReaperIntrinsicError *intrinsic_error,
    ReaperSystemError *system_error
);

const char *reaper_intrinsic_domain_name(ReaperIntrinsicDomain domain);
const char *reaper_intrinsic_backend_name(ReaperIntrinsicBackend backend);
const char *reaper_intrinsic_status_name(ReaperIntrinsicStatus status);
const char *reaper_intrinsic_result_name(ReaperIntrinsicResult result);

#ifdef __cplusplus
}
#endif

#endif
