#ifndef REAPER_SEMANTIC_OBLIGATIONS_H
#define REAPER_SEMANTIC_OBLIGATIONS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_SEMANTIC_OBLIGATIONS_VERSION 1u
#define REAPER_SEMANTIC_NO_ID UINT32_MAX

/* Keep these bits aligned with the Reaper Plan IR v1 effect catalogue. */
enum {
    REAPER_EFFECT_FILE_READ = 1u << 0,
    REAPER_EFFECT_FILE_WRITE = 1u << 1,
    REAPER_EFFECT_PROCESS = 1u << 2,
    REAPER_EFFECT_CLOCK = 1u << 3,
    REAPER_EFFECT_NETWORK = 1u << 4,
    REAPER_EFFECT_DEVICE_READ = 1u << 5,
    REAPER_EFFECT_DEVICE_WRITE = 1u << 6,
    REAPER_EFFECT_RANDOMNESS = 1u << 7,
    REAPER_EFFECT_ALL = (1u << 8) - 1u
};

typedef enum {
    REAPER_SEMANTIC_ERROR_NONE = 0,
    REAPER_SEMANTIC_ERROR_MODULE,
    REAPER_SEMANTIC_ERROR_TARGET,
    REAPER_SEMANTIC_ERROR_EFFECT,
    REAPER_SEMANTIC_ERROR_CALL,
    REAPER_SEMANTIC_ERROR_UNDECLARED_EFFECT,
    REAPER_SEMANTIC_ERROR_CAPABILITY,
    REAPER_SEMANTIC_ERROR_BUDGET,
    REAPER_SEMANTIC_ERROR_REGION,
    REAPER_SEMANTIC_ERROR_OWNERSHIP,
    REAPER_SEMANTIC_ERROR_MEMORY
} ReaperSemanticErrorCode;

typedef enum {
    REAPER_SEMANTIC_ABI_HOST_C = 1,
    REAPER_SEMANTIC_ABI_DABI64 = 2
} ReaperSemanticCallingConvention;

typedef struct {
    const char *target_triple;
    uint32_t pointer_size;
    uint32_t pointer_alignment;
    ReaperSemanticCallingConvention calling_convention;
    uint32_t abi_version;
} ReaperSemanticTarget;

typedef struct {
    uint32_t id;
    uint32_t direct_effects;
    uint32_t declared_effects;
    const uint32_t *callees;
    size_t callee_count;
} ReaperSemanticFunction;

typedef struct {
    uint32_t id;
    uint32_t parent_id; /* REAPER_SEMANTIC_NO_ID for a root region. */
} ReaperSemanticRegion;

typedef enum {
    REAPER_SEMANTIC_OWNED = 1,
    REAPER_SEMANTIC_BORROWED = 2
} ReaperSemanticOwnership;

typedef struct {
    uint32_t id;
    uint32_t region_id;
    ReaperSemanticOwnership ownership;
    uint8_t must_consume;
    uint8_t mutable_access; /* Borrowed resources may be reborrowed mutably only when set. */
} ReaperSemanticResource;

typedef enum {
    REAPER_SEMANTIC_READ = 1,
    REAPER_SEMANTIC_WRITE,
    REAPER_SEMANTIC_BORROW_SHARED,
    REAPER_SEMANTIC_BORROW_MUT,
    REAPER_SEMANTIC_END_BORROW,
    REAPER_SEMANTIC_MOVE,
    REAPER_SEMANTIC_DROP,
    REAPER_SEMANTIC_BORROW_READ,
    REAPER_SEMANTIC_BORROW_WRITE
} ReaperSemanticOwnershipOperation;

typedef struct {
    uint32_t resource_id;
    ReaperSemanticOwnershipOperation operation;
    uint32_t borrow_id; /* Required only for borrow/end-borrow operations. */
    uint32_t region_id; /* Required only for borrow operations. */
} ReaperSemanticOwnershipEvent;

typedef struct {
    uint64_t max_steps;
    uint64_t max_memory_bytes;
    uint64_t max_wall_time_ms;
    uint64_t max_child_processes;
    uint64_t estimated_steps;
    uint64_t estimated_memory_bytes;
    uint64_t estimated_wall_time_ms;
    uint64_t estimated_child_processes;
} ReaperSemanticBudget;

typedef struct {
    uint32_t version;
    ReaperSemanticTarget target;
    uint32_t granted_effects;
    const ReaperSemanticFunction *functions;
    size_t function_count;
    const ReaperSemanticRegion *regions;
    size_t region_count;
    const ReaperSemanticResource *resources;
    size_t resource_count;
    const ReaperSemanticOwnershipEvent *ownership_events;
    size_t ownership_event_count;
    ReaperSemanticBudget budget;
} ReaperSemanticContract;

typedef struct {
    ReaperSemanticErrorCode code;
    size_t item_index;
    char message[192];
} ReaperSemanticError;

/*
 * Validate transitive function effects, target ABI shape, static resource
 * budgets, region ancestry and a linearized ownership-event trace.
 *
 * On success, inferred_effects (when non-NULL) receives one effect bitmask per
 * function, in the same order as contract->functions. This is a static
 * admission check; it does not grant host capabilities, measure runtime cost,
 * or prove ownership safety across unlinearized CFG branches.
 */
int reaper_semantic_contract_verify(
    const ReaperSemanticContract *contract,
    uint32_t *inferred_effects,
    size_t inferred_capacity,
    ReaperSemanticError *error
);

const char *reaper_semantic_error_name(ReaperSemanticErrorCode code);

#ifdef __cplusplus
}
#endif

#endif
