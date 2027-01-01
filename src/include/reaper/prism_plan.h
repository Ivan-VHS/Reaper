#ifndef REAPER_PRISM_PLAN_H
#define REAPER_PRISM_PLAN_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_PRISM_PLAN_ABI_VERSION 1U
#define REAPER_PRISM_PLAN_MAX_TASKS 256U
#define REAPER_PRISM_PLAN_MAX_DEPENDENCIES 4096U
#define REAPER_PRISM_PLAN_ID_MAX 64U

typedef enum {
    REAPER_PRISM_PLAN_OK = 0,
    REAPER_PRISM_PLAN_INVALID_ARGUMENT,
    REAPER_PRISM_PLAN_LIMIT_EXCEEDED,
    REAPER_PRISM_PLAN_INVALID_IDENTIFIER,
    REAPER_PRISM_PLAN_DUPLICATE_TASK,
    REAPER_PRISM_PLAN_UNKNOWN_TASK,
    REAPER_PRISM_PLAN_SELF_DEPENDENCY,
    REAPER_PRISM_PLAN_DUPLICATE_DEPENDENCY,
    REAPER_PRISM_PLAN_CYCLE,
    REAPER_PRISM_PLAN_OUTPUT_TOO_SMALL
} ReaperPrismPlanStatus;

typedef struct {
    const char *id;
} ReaperPrismTask;

/* task_id depends on dependency_id; execution order places dependency first. */
typedef struct {
    const char *task_id;
    const char *dependency_id;
} ReaperPrismDependency;

typedef struct {
    ReaperPrismPlanStatus status;
    size_t input_index;
} ReaperPrismPlanError;

/*
 * Build a deterministic dependency-first order.
 * Read-only, bounded, allocation-free and all-or-nothing.
 * Equal-ready tasks are ordered by ASCII identifier.
 * ordered_count is required. On OUTPUT_TOO_SMALL it receives task_count;
 * on other failures it receives zero. error is optional.
 */
ReaperPrismPlanStatus reaper_prism_plan_order(
    const ReaperPrismTask *tasks,
    size_t task_count,
    const ReaperPrismDependency *dependencies,
    size_t dependency_count,
    size_t *ordered_indices,
    size_t ordered_capacity,
    size_t *ordered_count,
    ReaperPrismPlanError *error
);

const char *reaper_prism_plan_status_name(ReaperPrismPlanStatus status);

#ifdef __cplusplus
}
#endif

#endif
