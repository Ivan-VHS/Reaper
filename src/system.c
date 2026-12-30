#include "reaper/system.h"

#include <stdio.h>
#include <string.h>

static void set_error(ReaperSystemError *error, ReaperSystemStatus status,
                      ReaperSystemOperation operation, const char *message) {
    if (error == NULL) return;
    error->status = status;
    error->operation = operation;
    (void)snprintf(error->message, sizeof(error->message), "%s", message);
}

ReaperSystemStatus reaper_system_host_validate(
    const ReaperSystemHost *host,
    ReaperSystemError *error
) {
    if (host == NULL) {
        set_error(error, REAPER_SYSTEM_INVALID_ARGUMENT, REAPER_SYSTEM_OP_INVALID,
                  "host is null");
        return REAPER_SYSTEM_INVALID_ARGUMENT;
    }
    if (host->abi_version != REAPER_SYSTEM_ABI_VERSION ||
        host->struct_size < (uint32_t)sizeof(ReaperSystemHost)) {
        set_error(error, REAPER_SYSTEM_UNSUPPORTED_ABI, REAPER_SYSTEM_OP_INVALID,
                  "host ABI version or structure size is unsupported");
        return REAPER_SYSTEM_UNSUPPORTED_ABI;
    }
    if (host->dispatch == NULL ||
        (host->granted_capabilities & ~REAPER_SYSTEM_CAP_KNOWN_MASK) != 0U) {
        set_error(error, REAPER_SYSTEM_INVALID_ARGUMENT, REAPER_SYSTEM_OP_INVALID,
                  "host dispatch or capability mask is invalid");
        return REAPER_SYSTEM_INVALID_ARGUMENT;
    }
    set_error(error, REAPER_SYSTEM_OK, REAPER_SYSTEM_OP_INVALID, "ok");
    return REAPER_SYSTEM_OK;
}

ReaperSystemStatus reaper_system_invoke(
    const ReaperSystemHost *host,
    ReaperSystemOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size,
    ReaperSystemError *error
) {
    const ReaperSystemOperationInfo *info;
    ReaperSystemStatus status;
    size_t produced = 0U;
    int host_status;

    if (output_size == NULL) {
        set_error(error, REAPER_SYSTEM_INVALID_ARGUMENT, operation,
                  "output_size is required");
        return REAPER_SYSTEM_INVALID_ARGUMENT;
    }
    *output_size = 0U;

    status = reaper_system_host_validate(host, error);
    if (status != REAPER_SYSTEM_OK) {
        if (error != NULL) error->operation = operation;
        return status;
    }

    info = reaper_system_operation_find(operation);
    if (info == NULL) {
        set_error(error, REAPER_SYSTEM_UNKNOWN_OPERATION, operation,
                  "operation is not registered in system ABI v1");
        return REAPER_SYSTEM_UNKNOWN_OPERATION;
    }
    if ((host->granted_capabilities & info->required_capabilities) !=
        info->required_capabilities) {
        set_error(error, REAPER_SYSTEM_ACCESS_DENIED, operation,
                  "host did not grant the operation capability");
        return REAPER_SYSTEM_ACCESS_DENIED;
    }
    if ((input_size > 0U && input == NULL) ||
        (output_capacity > 0U && output == NULL)) {
        set_error(error, REAPER_SYSTEM_INVALID_ARGUMENT, operation,
                  "non-empty buffers require valid pointers");
        return REAPER_SYSTEM_INVALID_ARGUMENT;
    }
    if (input_size > REAPER_SYSTEM_MAX_IO_BYTES ||
        output_capacity > REAPER_SYSTEM_MAX_IO_BYTES) {
        set_error(error, REAPER_SYSTEM_IO_LIMIT, operation,
                  "system ABI buffers exceed the one MiB limit");
        return REAPER_SYSTEM_IO_LIMIT;
    }

    host_status = host->dispatch(host->context, operation, input, input_size,
                                 output, output_capacity, &produced);
    if (host_status != 0) {
        set_error(error, REAPER_SYSTEM_HOST_FAILURE, operation,
                  "host adapter reported an operation failure");
        return REAPER_SYSTEM_HOST_FAILURE;
    }
    if (produced > output_capacity) {
        set_error(error, REAPER_SYSTEM_HOST_CONTRACT_VIOLATION, operation,
                  "host adapter returned a size larger than output capacity");
        return REAPER_SYSTEM_HOST_CONTRACT_VIOLATION;
    }

    *output_size = produced;
    set_error(error, REAPER_SYSTEM_OK, operation, "ok");
    return REAPER_SYSTEM_OK;
}

const char *reaper_system_status_name(ReaperSystemStatus status) {
    switch (status) {
        case REAPER_SYSTEM_OK: return "ok";
        case REAPER_SYSTEM_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_SYSTEM_UNSUPPORTED_ABI: return "unsupported-abi";
        case REAPER_SYSTEM_UNKNOWN_OPERATION: return "unknown-operation";
        case REAPER_SYSTEM_ACCESS_DENIED: return "access-denied";
        case REAPER_SYSTEM_IO_LIMIT: return "io-limit";
        case REAPER_SYSTEM_HOST_FAILURE: return "host-failure";
        case REAPER_SYSTEM_HOST_CONTRACT_VIOLATION: return "host-contract-violation";
    }
    return "unknown-status";
}
