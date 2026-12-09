#include "reaper/prism_runtime.h"

#include <string.h>

#define REAPER_PRISM_REQUIRED_INVARIANTS ( \
    REAPER_PRISM_INVARIANT_NON_DESTRUCTIVE | \
    REAPER_PRISM_INVARIANT_DETERMINISTIC_ORDER \
)
#define REAPER_PRISM_KNOWN_INVARIANTS ( \
    REAPER_PRISM_REQUIRED_INVARIANTS | \
    REAPER_PRISM_INVARIANT_TRACEABLE_STEPS | \
    REAPER_PRISM_INVARIANT_VERIFY_EACH_STEP \
)

static reaper_prism_status_t finish(
    reaper_prism_result_v1_t *result,
    reaper_prism_status_t status
) {
    result->status = status;
    return status;
}

static int valid_identifier(const char *value) {
    size_t length = 0U;
    if (value == NULL || value[0] == '\0') {
        return 0;
    }
    while (value[length] != '\0') {
        const unsigned char ch = (unsigned char)value[length];
        const int first_alpha =
            (ch >= (unsigned char)'A' && ch <= (unsigned char)'Z') ||
            (ch >= (unsigned char)'a' && ch <= (unsigned char)'z') ||
            ch == (unsigned char)'_';
        const int alpha = first_alpha;
        const int digit = ch >= (unsigned char)'0' && ch <= (unsigned char)'9';
        if ((length == 0U && !first_alpha) ||
            (length != 0U && !alpha && !digit) ||
            length >= REAPER_PRISM_MAX_IDENTIFIER_BYTES) {
            return 0;
        }
        ++length;
    }
    return length != 0U;
}

static int buffers_overlap(
    const uint8_t *left,
    size_t left_length,
    const uint8_t *right,
    size_t right_length
) {
    const uintptr_t left_start = (uintptr_t)left;
    const uintptr_t right_start = (uintptr_t)right;
    uintptr_t left_end;
    uintptr_t right_end;

    if (left_length > (size_t)(UINTPTR_MAX - left_start) ||
        right_length > (size_t)(UINTPTR_MAX - right_start)) {
        return 1;
    }
    left_end = left_start + (uintptr_t)left_length;
    right_end = right_start + (uintptr_t)right_length;
    return left_start < right_end && right_start < left_end;
}

static const reaper_prism_capability_v1_t *find_capability(
    const reaper_prism_vtoraya_v1_t *vtoraya,
    const char *id
) {
    for (size_t i = 0U; i < vtoraya->capability_count; ++i) {
        if (strcmp(vtoraya->capabilities[i].id, id) == 0) {
            return &vtoraya->capabilities[i];
        }
    }
    return NULL;
}

static reaper_prism_status_t rollback(
    const reaper_prism_osnova_v1_t *osnova,
    void *context,
    size_t snapshot_length,
    reaper_prism_result_v1_t *result,
    reaper_prism_status_t original_status
) {
    if (osnova->restore(context, osnova->checkpoint_buffer, snapshot_length) != 0) {
        return finish(result, REAPER_PRISM_ROLLBACK_FAILED);
    }
    result->rolled_back = 1U;
    return finish(result, original_status);
}

static void trace_step(
    const reaper_prism_osnova_v1_t *osnova,
    void *context,
    const char *id,
    size_t index,
    reaper_prism_status_t status,
    uint32_t used_fallback
) {
    if (osnova->trace != NULL) {
        osnova->trace(context, id, index, status, used_fallback);
    }
}

reaper_prism_status_t reaper_prism_execute_v1(
    const reaper_prism_plan_v1_t *plan,
    void *context,
    reaper_prism_result_v1_t *result
) {
    const reaper_prism_osnova_v1_t *osnova;
    const reaper_prism_vtoraya_v1_t *vtoraya;
    size_t snapshot_length = 0U;
    if (result == NULL ||
        result->struct_size != (uint32_t)sizeof(*result) ||
        result->abi_version != REAPER_PRISM_RUNTIME_ABI_VERSION) {
        return REAPER_PRISM_INVALID_ARGUMENT;
    }
    result->status = REAPER_PRISM_INVALID_ARGUMENT;
    result->completed_steps = 0U;
    result->failed_step_index = SIZE_MAX;
    result->used_fallback_count = 0U;
    result->rolled_back = 0U;

    if (plan == NULL || context == NULL) {
        return finish(result, REAPER_PRISM_INVALID_ARGUMENT);
    }
    if (plan->struct_size != (uint32_t)sizeof(*plan) ||
        plan->abi_version != REAPER_PRISM_RUNTIME_ABI_VERSION) {
        return finish(result, REAPER_PRISM_ABI_MISMATCH);
    }
    osnova = plan->osnova;
    vtoraya = plan->vtoraya;
    if (osnova == NULL || vtoraya == NULL) {
        return finish(result, REAPER_PRISM_INVALID_ARGUMENT);
    }
    if (osnova->struct_size != (uint32_t)sizeof(*osnova) ||
        vtoraya->struct_size != (uint32_t)sizeof(*vtoraya) ||
        osnova->abi_version != REAPER_PRISM_RUNTIME_ABI_VERSION ||
        vtoraya->abi_version != REAPER_PRISM_RUNTIME_ABI_VERSION) {
        return finish(result, REAPER_PRISM_ABI_MISMATCH);
    }

    if ((osnova->invariant_flags & ~REAPER_PRISM_KNOWN_INVARIANTS) != 0U ||
        (osnova->invariant_flags & REAPER_PRISM_REQUIRED_INVARIANTS) !=
            REAPER_PRISM_REQUIRED_INVARIANTS) {
        return finish(result, REAPER_PRISM_INVALID_ARGUMENT);
    }
    if (osnova->max_steps == 0U ||
        osnova->max_steps > REAPER_PRISM_MAX_STEPS ||
        plan->ordered_capability_count > osnova->max_steps ||
        plan->ordered_capability_count > REAPER_PRISM_MAX_STEPS ||
        vtoraya->capability_count == 0U ||
        vtoraya->capability_count > REAPER_PRISM_MAX_CAPABILITIES) {
        return finish(result, REAPER_PRISM_LIMIT_EXCEEDED);
    }
    if (plan->ordered_capability_count != 0U &&
        plan->ordered_capabilities == NULL) {
        return finish(result, REAPER_PRISM_INVALID_ARGUMENT);
    }
    if (vtoraya->capabilities == NULL ||
        osnova->checkpoint_buffer == NULL ||
        osnova->checkpoint_capacity == 0U ||
        osnova->checkpoint_capacity > REAPER_PRISM_MAX_CHECKPOINT_BYTES ||
        osnova->capture == NULL || osnova->restore == NULL) {
        return finish(result, REAPER_PRISM_INVALID_ARGUMENT);
    }
    if ((osnova->invariant_flags & REAPER_PRISM_INVARIANT_TRACEABLE_STEPS) != 0U &&
        osnova->trace == NULL) {
        return finish(result, REAPER_PRISM_TRACE_REQUIRED);
    }
    if ((osnova->invariant_flags & REAPER_PRISM_INVARIANT_VERIFY_EACH_STEP) != 0U &&
        osnova->verify == NULL) {
        return finish(result, REAPER_PRISM_INVALID_ARGUMENT);
    }

    for (size_t i = 0U; i < vtoraya->capability_count; ++i) {
        const reaper_prism_capability_v1_t *capability = &vtoraya->capabilities[i];
        if (capability->struct_size != (uint32_t)sizeof(*capability) ||
            capability->abi_version != REAPER_PRISM_RUNTIME_ABI_VERSION) {
            return finish(result, REAPER_PRISM_ABI_MISMATCH);
        }
        if (!valid_identifier(capability->id) || capability->apply == NULL) {
            return finish(result, REAPER_PRISM_INVALID_IDENTIFIER);
        }
        for (size_t j = 0U; j < i; ++j) {
            if (strcmp(vtoraya->capabilities[j].id, capability->id) == 0) {
                return finish(result, REAPER_PRISM_DUPLICATE_CAPABILITY);
            }
        }
    }

    for (size_t i = 0U; i < plan->ordered_capability_count; ++i) {
        const reaper_prism_capability_v1_t *capability =
            find_capability(vtoraya, plan->ordered_capabilities[i]);
        if (capability != NULL && capability->fallback != NULL &&
            (osnova->step_buffer == NULL || osnova->step_capacity == 0U ||
             osnova->step_capacity > REAPER_PRISM_MAX_CHECKPOINT_BYTES)) {
            return finish(result, REAPER_PRISM_INVALID_ARGUMENT);
        }
        if (capability != NULL && capability->fallback != NULL &&
            buffers_overlap(osnova->checkpoint_buffer,
                            osnova->checkpoint_capacity,
                            osnova->step_buffer,
                            osnova->step_capacity)) {
            return finish(result, REAPER_PRISM_INVALID_ARGUMENT);
        }
    }

    for (size_t i = 0U; i < plan->ordered_capability_count; ++i) {
        const char *id = plan->ordered_capabilities[i];
        if (!valid_identifier(id)) {
            return finish(result, REAPER_PRISM_INVALID_IDENTIFIER);
        }
        if (find_capability(vtoraya, id) == NULL) {
            return finish(result, REAPER_PRISM_CAPABILITY_NOT_FOUND);
        }
        for (size_t j = 0U; j < i; ++j) {
            if (strcmp(plan->ordered_capabilities[j], id) == 0) {
                return finish(result, REAPER_PRISM_DUPLICATE_CAPABILITY);
            }
        }
    }

    if (osnova->capture(context, osnova->checkpoint_buffer,
                        osnova->checkpoint_capacity, &snapshot_length) != 0 ||
        snapshot_length > osnova->checkpoint_capacity) {
        return finish(result, REAPER_PRISM_CHECKPOINT_FAILED);
    }

    for (size_t i = 0U; i < plan->ordered_capability_count; ++i) {
        const char *id = plan->ordered_capabilities[i];
        const reaper_prism_capability_v1_t *capability = find_capability(vtoraya, id);
        uint32_t used_fallback = 0U;
        size_t step_snapshot_length = 0U;
        int step_status;

        if (capability->fallback != NULL &&
            (osnova->capture(context, osnova->step_buffer,
                             osnova->step_capacity, &step_snapshot_length) != 0 ||
             step_snapshot_length > osnova->step_capacity)) {
            result->failed_step_index = i;
            return rollback(osnova, context, snapshot_length, result,
                            REAPER_PRISM_CHECKPOINT_FAILED);
        }

        step_status = capability->apply(context, capability->user_data);
        if (step_status != 0 && capability->fallback != NULL) {
            if (osnova->restore(context, osnova->step_buffer,
                                step_snapshot_length) != 0) {
                result->failed_step_index = i;
                return rollback(osnova, context, snapshot_length, result,
                                REAPER_PRISM_ROLLBACK_FAILED);
            }
            used_fallback = 1U;
            step_status = capability->fallback(context, capability->user_data);
        }
        if (step_status != 0) {
            trace_step(osnova, context, id, i, REAPER_PRISM_STEP_FAILED,
                       used_fallback);
            result->failed_step_index = i;
            return rollback(osnova, context, snapshot_length, result,
                            REAPER_PRISM_STEP_FAILED);
        }
        if (osnova->verify != NULL &&
            osnova->verify(context, osnova->checkpoint_buffer, snapshot_length) != 0) {
            trace_step(osnova, context, id, i, REAPER_PRISM_INVARIANT_FAILED,
                       used_fallback);
            result->failed_step_index = i;
            return rollback(osnova, context, snapshot_length, result,
                            REAPER_PRISM_INVARIANT_FAILED);
        }

        ++result->completed_steps;
        if (used_fallback != 0U) {
            ++result->used_fallback_count;
        }
        trace_step(osnova, context, id, i, REAPER_PRISM_OK, used_fallback);
    }

    return finish(result, REAPER_PRISM_OK);
}

const char *reaper_prism_status_name(reaper_prism_status_t status) {
    switch (status) {
        case REAPER_PRISM_OK: return "ok";
        case REAPER_PRISM_INVALID_ARGUMENT: return "invalid_argument";
        case REAPER_PRISM_ABI_MISMATCH: return "abi_mismatch";
        case REAPER_PRISM_LIMIT_EXCEEDED: return "limit_exceeded";
        case REAPER_PRISM_INVALID_IDENTIFIER: return "invalid_identifier";
        case REAPER_PRISM_DUPLICATE_CAPABILITY: return "duplicate_capability";
        case REAPER_PRISM_CAPABILITY_NOT_FOUND: return "capability_not_found";
        case REAPER_PRISM_CHECKPOINT_FAILED: return "checkpoint_failed";
        case REAPER_PRISM_STEP_FAILED: return "step_failed";
        case REAPER_PRISM_INVARIANT_FAILED: return "invariant_failed";
        case REAPER_PRISM_ROLLBACK_FAILED: return "rollback_failed";
        case REAPER_PRISM_TRACE_REQUIRED: return "trace_required";
        default: return "unknown";
    }
}
