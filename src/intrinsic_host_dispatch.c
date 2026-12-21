#include "reaper/intrinsics.h"

#include <stdio.h>
#include <string.h>

static void set_intrinsic_host_error(
    ReaperIntrinsicError *error,
    ReaperIntrinsicResult code,
    const char *message
) {
    if (error == NULL) {
        return;
    }
    error->code = code;
    error->intrinsic[0] = '\0';
    (void)snprintf(error->message, sizeof error->message, "%s",
                   message != NULL ? message : "host intrinsic failed");
}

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
) {
    ReaperIntrinsicPlan plan;
    ReaperIntrinsicResult intrinsic_status;
    ReaperSystemStatus host_status;

    if (output_size == NULL) {
        set_intrinsic_host_error(intrinsic_error,
                                 REAPER_INTRINSIC_INVALID_ARGUMENT,
                                 "output_size is required");
        return REAPER_INTRINSIC_INVALID_ARGUMENT;
    }
    *output_size = 0U;
    if (system_error != NULL) {
        system_error->status = REAPER_SYSTEM_INVALID_ARGUMENT;
        system_error->operation = REAPER_SYSTEM_OP_INVALID;
        (void)snprintf(system_error->message, sizeof system_error->message,
                       "%s", "host operation has not been invoked");
    }

    intrinsic_status = reaper_intrinsic_resolve(
        request, &plan, intrinsic_error);
    if (intrinsic_status != REAPER_INTRINSIC_OK) {
        return intrinsic_status;
    }

    if (plan.backend != REAPER_INTRINSIC_BACKEND_SYSTEM_HOST ||
        plan.status != REAPER_INTRINSIC_STATUS_HOST_ABI_ROUTE ||
        plan.host_operation == REAPER_SYSTEM_OP_INVALID) {
        set_intrinsic_host_error(
            intrinsic_error, REAPER_INTRINSIC_NOT_EXECUTABLE,
            "resolved intrinsic has no executable SystemHost v1 route");
        return REAPER_INTRINSIC_NOT_EXECUTABLE;
    }

    host_status = reaper_system_invoke(
        host, plan.host_operation, input, input_size,
        output, output_capacity, output_size, system_error);
    if (host_status != REAPER_SYSTEM_OK) {
        set_intrinsic_host_error(
            intrinsic_error, REAPER_INTRINSIC_HOST_FAILURE,
            system_error != NULL ? system_error->message
                                : "SystemHost v1 dispatch failed");
        return REAPER_INTRINSIC_HOST_FAILURE;
    }

    set_intrinsic_host_error(intrinsic_error, REAPER_INTRINSIC_OK, "ok");
    return REAPER_INTRINSIC_OK;
}
