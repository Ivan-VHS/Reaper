#include "reaper/volt15.h"

#include "reaper/intrinsics.h"

#include <stdio.h>
#include <string.h>

static ReaperVolt15Status dispatch_failure(
    ReaperVolt15Error *error,
    ReaperVolt15Status status,
    uint32_t module_id,
    const char *message
) {
    if (error != NULL) {
        error->code = status;
        error->module_id = module_id;
        (void)snprintf(error->message, sizeof error->message, "%s",
                       message != NULL ? message : "VOLT15 intrinsic dispatch failed");
    }
    return status;
}

static ReaperVolt15Status map_intrinsic_failure(ReaperIntrinsicResult result) {
    switch (result) {
    case REAPER_INTRINSIC_EFFECT_DENIED:
        return REAPER_VOLT15_EFFECT_DENIED;
    case REAPER_INTRINSIC_CAPABILITY_DENIED:
        return REAPER_VOLT15_CAPABILITY_DENIED;
    case REAPER_INTRINSIC_TARGET_DENIED:
        return REAPER_VOLT15_TARGET_DENIED;
    default:
        return REAPER_VOLT15_INVALID_ARGUMENT;
    }
}

ReaperVolt15Status reaper_volt15_execute_authorized(
    uint32_t module_id,
    const ReaperVolt15Context *context,
    uint32_t target,
    uint64_t available_effects,
    uint64_t granted_capabilities,
    ReaperVolt15Result *result,
    ReaperVolt15Error *error
) {
    const ReaperIntrinsicRequest request = {
        "volt15.execute",
        3U,
        0U,
        target,
        available_effects,
        granted_capabilities
    };
    ReaperIntrinsicPlan plan;
    ReaperIntrinsicError intrinsic_error;
    ReaperIntrinsicResult resolved;

    if (error != NULL) {
        error->code = REAPER_VOLT15_OK;
        error->module_id = module_id;
        error->message[0] = '\0';
    }
    if (result == NULL) {
        return dispatch_failure(error, REAPER_VOLT15_INVALID_ARGUMENT,
                                module_id, "VOLT15 result output is required");
    }

    resolved = reaper_intrinsic_resolve(&request, &plan, &intrinsic_error);
    if (resolved != REAPER_INTRINSIC_OK) {
        const ReaperVolt15Status mapped = map_intrinsic_failure(resolved);
        return dispatch_failure(error, mapped, module_id,
                                intrinsic_error.message);
    }

    if (plan.intrinsic == NULL ||
        plan.intrinsic->id != REAPER_INTRINSIC_VOLT15_EXECUTE ||
        plan.backend != REAPER_INTRINSIC_BACKEND_RUNTIME ||
        plan.status != REAPER_INTRINSIC_STATUS_NATIVE_RUNTIME ||
        plan.target != target) {
        return dispatch_failure(error, REAPER_VOLT15_FORMAT_ERROR, module_id,
                                "resolved VOLT15 intrinsic plan does not match the native runtime contract");
    }

    /* The intrinsic gate is complete; the native handler commits output on success. */
    return reaper_volt15_execute(module_id, context, result, error);
}

