#ifndef REAPER_TOOLFORGE_PLAN_H
#define REAPER_TOOLFORGE_PLAN_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_TOOLFORGE_MAX_NODES 128U
#define REAPER_TOOLFORGE_MAX_DEPENDENCIES 16U
#define REAPER_TOOLFORGE_MAX_COMPENSATIONS 128U
#define REAPER_TOOLFORGE_MAX_BUDGET_MS UINT64_C(3600000)
#define REAPER_TOOLFORGE_MAX_MEMORY_BYTES UINT64_C(1073741824)

#define REAPER_TOOLFORGE_NODE_READ_ONLY        (UINT8_C(1) << 0)
#define REAPER_TOOLFORGE_NODE_MUTATING         (UINT8_C(1) << 1)
#define REAPER_TOOLFORGE_NODE_DESTRUCTIVE      (UINT8_C(1) << 2)
#define REAPER_TOOLFORGE_NODE_APPROVAL_REQUIRED (UINT8_C(1) << 3)
#define REAPER_TOOLFORGE_NODE_IDEMPOTENT       (UINT8_C(1) << 4)
#define REAPER_TOOLFORGE_NODE_HOST_BOUND       (UINT8_C(1) << 5)
#define REAPER_TOOLFORGE_NODE_KNOWN_FLAGS      ((UINT8_C(1) << 6) - UINT8_C(1))

#define REAPER_TOOLFORGE_EFFECT_FILE_READ   (UINT64_C(1) << 0)
#define REAPER_TOOLFORGE_EFFECT_FILE_WRITE  (UINT64_C(1) << 1)
#define REAPER_TOOLFORGE_EFFECT_PROCESS     (UINT64_C(1) << 2)
#define REAPER_TOOLFORGE_EFFECT_CLOCK       (UINT64_C(1) << 3)
#define REAPER_TOOLFORGE_EFFECT_NETWORK     (UINT64_C(1) << 4)
#define REAPER_TOOLFORGE_EFFECT_DEVICE_READ (UINT64_C(1) << 5)
#define REAPER_TOOLFORGE_EFFECT_DEVICE_WRITE (UINT64_C(1) << 6)
#define REAPER_TOOLFORGE_EFFECT_RANDOMNESS  (UINT64_C(1) << 7)
#define REAPER_TOOLFORGE_EFFECT_KNOWN_MASK  ((UINT64_C(1) << 8) - UINT64_C(1))
#define REAPER_TOOLFORGE_MUTATING_EFFECT_MASK (REAPER_TOOLFORGE_EFFECT_FILE_WRITE | REAPER_TOOLFORGE_EFFECT_DEVICE_WRITE)
#define REAPER_TOOLFORGE_CAP_KNOWN_MASK     ((UINT64_C(1) << 17) - UINT64_C(1))

typedef enum {
    REAPER_TOOLFORGE_PLAN_OK = 0,
    REAPER_TOOLFORGE_PLAN_INVALID_ARGUMENT,
    REAPER_TOOLFORGE_PLAN_NODE_LIMIT,
    REAPER_TOOLFORGE_PLAN_INVALID_NODE,
    REAPER_TOOLFORGE_PLAN_DUPLICATE_NODE,
    REAPER_TOOLFORGE_PLAN_INVALID_DEPENDENCY,
    REAPER_TOOLFORGE_PLAN_DUPLICATE_DEPENDENCY,
    REAPER_TOOLFORGE_PLAN_CYCLE,
    REAPER_TOOLFORGE_PLAN_CAPABILITY_DENIED,
    REAPER_TOOLFORGE_PLAN_EFFECT_DENIED,
    REAPER_TOOLFORGE_PLAN_BUDGET_EXCEEDED,
    REAPER_TOOLFORGE_PLAN_MEMORY_EXCEEDED,
    REAPER_TOOLFORGE_PLAN_INVALID_FLAGS,
    REAPER_TOOLFORGE_PLAN_COMPENSATION_REQUIRED,
    REAPER_TOOLFORGE_PLAN_UNKNOWN_EFFECT,
    REAPER_TOOLFORGE_PLAN_UNKNOWN_CAPABILITY
} ReaperToolforgePlanStatus;

typedef struct {
    uint32_t id;
    uint32_t dependencies[REAPER_TOOLFORGE_MAX_DEPENDENCIES];
    uint8_t dependency_count;
    uint8_t flags;
    uint16_t reserved;
    uint64_t required_capabilities;
    uint64_t effects;
    uint32_t budget_ms;
    uint64_t memory_bytes;
    uint32_t compensation_id;
} ReaperToolforgePlanNode;

typedef struct {
    const ReaperToolforgePlanNode *nodes;
    size_t node_count;
    const uint32_t *compensation_ids;
    size_t compensation_count;
    uint64_t granted_capabilities;
    uint64_t allowed_effects;
    uint64_t budget_limit_ms;
    uint64_t memory_limit_bytes;
} ReaperToolforgePlan;

typedef struct {
    ReaperToolforgePlanStatus status;
    uint32_t node_id;
    uint32_t related_id;
} ReaperToolforgePlanError;

typedef struct {
    uint32_t order[REAPER_TOOLFORGE_MAX_NODES];
    size_t order_count;
    uint64_t total_budget_ms;
    uint64_t peak_memory_bytes;
    uint64_t required_capabilities;
    uint64_t effects;
    size_t mutating_nodes;
    size_t approval_required_nodes;
    size_t destructive_nodes;
} ReaperToolforgePlanReport;

/*
 * Validates and deterministically orders a bounded DAG.
 *
 * The planner performs no allocation and no host operation. It uses the lowest
 * ready node ID as a stable tie-break. Budget is conservatively summed for a
 * serial executor; peak memory is the largest single-node reservation.
 */
ReaperToolforgePlanStatus reaper_toolforge_plan_validate(
    const ReaperToolforgePlan *plan,
    ReaperToolforgePlanReport *report,
    ReaperToolforgePlanError *error
);

const char *reaper_toolforge_plan_status_name(ReaperToolforgePlanStatus status);

#ifdef __cplusplus
}
#endif

#endif
