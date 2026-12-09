#include "reaper/prism_plan.h"

#include <stdint.h>
#include <string.h>

static ReaperPrismPlanStatus set_error(
    ReaperPrismPlanError *error,
    ReaperPrismPlanStatus status,
    size_t input_index
) {
    if (error != NULL) {
        error->status = status;
        error->input_index = input_index;
    }
    return status;
}

static int valid_identifier(const char *value) {
    size_t length = 0U;

    if (value == NULL || value[0] < 'a' || value[0] > 'z') {
        return 0;
    }

    while (value[length] != '\0') {
        const char character = value[length];
        const int allowed =
            (character >= 'a' && character <= 'z') ||
            (character >= '0' && character <= '9') ||
            character == '.' || character == '_' || character == '-';

        if (!allowed || length >= REAPER_PRISM_PLAN_ID_MAX) {
            return 0;
        }
        ++length;
    }

    return length > 0U;
}

static size_t find_task(const ReaperPrismTask *tasks, size_t task_count, const char *id) {
    size_t index;

    for (index = 0U; index < task_count; ++index) {
        if (strcmp(tasks[index].id, id) == 0) {
            return index;
        }
    }
    return SIZE_MAX;
}

ReaperPrismPlanStatus reaper_prism_plan_order(
    const ReaperPrismTask *tasks,
    size_t task_count,
    const ReaperPrismDependency *dependencies,
    size_t dependency_count,
    size_t *ordered_indices,
    size_t ordered_capacity,
    size_t *ordered_count,
    ReaperPrismPlanError *error
) {
    uint8_t dependency_matrix[REAPER_PRISM_PLAN_MAX_TASKS][REAPER_PRISM_PLAN_MAX_TASKS] = {{0U}};
    uint8_t emitted[REAPER_PRISM_PLAN_MAX_TASKS] = {0U};
    size_t computed_order[REAPER_PRISM_PLAN_MAX_TASKS];
    size_t index;
    size_t order_count = 0U;

    if (ordered_count == NULL) {
        return set_error(error, REAPER_PRISM_PLAN_INVALID_ARGUMENT, SIZE_MAX);
    }
    *ordered_count = 0U;

    if ((task_count > 0U && tasks == NULL) ||
        (dependency_count > 0U && dependencies == NULL)) {
        return set_error(error, REAPER_PRISM_PLAN_INVALID_ARGUMENT, SIZE_MAX);
    }
    if (task_count > REAPER_PRISM_PLAN_MAX_TASKS ||
        dependency_count > REAPER_PRISM_PLAN_MAX_DEPENDENCIES) {
        return set_error(error, REAPER_PRISM_PLAN_LIMIT_EXCEEDED, SIZE_MAX);
    }

    for (index = 0U; index < task_count; ++index) {
        size_t previous;

        if (!valid_identifier(tasks[index].id)) {
            return set_error(error, REAPER_PRISM_PLAN_INVALID_IDENTIFIER, index);
        }
        for (previous = 0U; previous < index; ++previous) {
            if (strcmp(tasks[index].id, tasks[previous].id) == 0) {
                return set_error(error, REAPER_PRISM_PLAN_DUPLICATE_TASK, index);
            }
        }
    }

    for (index = 0U; index < dependency_count; ++index) {
        const ReaperPrismDependency *edge = &dependencies[index];
        size_t task_index;
        size_t dependency_index;

        if (!valid_identifier(edge->task_id) ||
            !valid_identifier(edge->dependency_id)) {
            return set_error(error, REAPER_PRISM_PLAN_INVALID_IDENTIFIER, index);
        }

        task_index = find_task(tasks, task_count, edge->task_id);
        dependency_index = find_task(tasks, task_count, edge->dependency_id);
        if (task_index == SIZE_MAX || dependency_index == SIZE_MAX) {
            return set_error(error, REAPER_PRISM_PLAN_UNKNOWN_TASK, index);
        }
        if (task_index == dependency_index) {
            return set_error(error, REAPER_PRISM_PLAN_SELF_DEPENDENCY, index);
        }
        if (dependency_matrix[task_index][dependency_index] != 0U) {
            return set_error(error, REAPER_PRISM_PLAN_DUPLICATE_DEPENDENCY, index);
        }
        dependency_matrix[task_index][dependency_index] = 1U;
    }

    while (order_count < task_count) {
        size_t best_index = SIZE_MAX;
        size_t candidate;

        for (candidate = 0U; candidate < task_count; ++candidate) {
            size_t dependency_index;
            int ready = 1;

            if (emitted[candidate] != 0U) {
                continue;
            }

            for (dependency_index = 0U; dependency_index < task_count; ++dependency_index) {
                if (dependency_matrix[candidate][dependency_index] != 0U &&
                    emitted[dependency_index] == 0U) {
                    ready = 0;
                    break;
                }
            }

            if (ready &&
                (best_index == SIZE_MAX ||
                 strcmp(tasks[candidate].id, tasks[best_index].id) < 0)) {
                best_index = candidate;
            }
        }

        if (best_index == SIZE_MAX) {
            return set_error(error, REAPER_PRISM_PLAN_CYCLE, SIZE_MAX);
        }

        computed_order[order_count] = best_index;
        emitted[best_index] = 1U;
        ++order_count;
    }

    *ordered_count = task_count;
    if (task_count > 0U && ordered_indices == NULL) {
        *ordered_count = 0U;
        return set_error(error, REAPER_PRISM_PLAN_INVALID_ARGUMENT, SIZE_MAX);
    }
    if (ordered_capacity < task_count) {
        return set_error(error, REAPER_PRISM_PLAN_OUTPUT_TOO_SMALL, SIZE_MAX);
    }

    for (index = 0U; index < task_count; ++index) {
        ordered_indices[index] = computed_order[index];
    }

    if (error != NULL) {
        error->status = REAPER_PRISM_PLAN_OK;
        error->input_index = SIZE_MAX;
    }
    return REAPER_PRISM_PLAN_OK;
}

const char *reaper_prism_plan_status_name(ReaperPrismPlanStatus status) {
    switch (status) {
    case REAPER_PRISM_PLAN_OK: return "ok";
    case REAPER_PRISM_PLAN_INVALID_ARGUMENT: return "invalid-argument";
    case REAPER_PRISM_PLAN_LIMIT_EXCEEDED: return "limit-exceeded";
    case REAPER_PRISM_PLAN_INVALID_IDENTIFIER: return "invalid-identifier";
    case REAPER_PRISM_PLAN_DUPLICATE_TASK: return "duplicate-task";
    case REAPER_PRISM_PLAN_UNKNOWN_TASK: return "unknown-task";
    case REAPER_PRISM_PLAN_SELF_DEPENDENCY: return "self-dependency";
    case REAPER_PRISM_PLAN_DUPLICATE_DEPENDENCY: return "duplicate-dependency";
    case REAPER_PRISM_PLAN_CYCLE: return "cycle";
    case REAPER_PRISM_PLAN_OUTPUT_TOO_SMALL: return "output-too-small";
    default: return "invalid-status";
    }
}
