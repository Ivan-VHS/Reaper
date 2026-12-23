#include "reaper/platform_runtime.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

typedef struct { uint64_t next_handle, last_seen_handle; uint32_t dispatch_count, close_count; int force_overflow; } MockHost;

static ReaperPlatformStatus mock_dispatch(void *userdata,
    const ReaperPlatformRequest *request, ReaperPlatformResponse *response) {
    MockHost *host = (MockHost *)userdata;
    ++host->dispatch_count;
    host->last_seen_handle = request->handle;
    if (request->operation == REAPER_PLATFORM_OP_HANDLE_CLOSE) { ++host->close_count; return REAPER_PLATFORM_OK; }
    if (request->operation == REAPER_PLATFORM_OP_FILE_OPEN_READ ||
        request->operation == REAPER_PLATFORM_OP_PROCESS_SPAWN ||
        request->operation == REAPER_PLATFORM_OP_GPU_BUFFER_CREATE) {
        response->value = ++host->next_handle; return REAPER_PLATFORM_OK;
    }
    if (request->operation == REAPER_PLATFORM_OP_FILE_READ) {
        static const char sample[] = "ok";
        if (host->force_overflow) response->output_size = response->output_capacity + 1u;
        else { assert(response->output_capacity >= sizeof sample - 1u); memcpy(response->output, sample, sizeof sample - 1u); response->output_size = (uint32_t)(sizeof sample - 1u); }
        return REAPER_PLATFORM_OK;
    }
    if (request->operation == REAPER_PLATFORM_OP_CLOCK_MONOTONIC) { response->value = UINT64_C(123456); return REAPER_PLATFORM_OK; }
    return REAPER_PLATFORM_OK;
}

int main(void) {
    MockHost host = { 100u, 0u, 0u, 0u, 0 };
    ReaperPlatformContext context;
    ReaperPlatformRequest request;
    ReaperPlatformResponse response;
    ReaperPlatformMetrics metrics;
    char output[8] = { 0 };
    uint64_t file_handle;
    assert(reaper_platform_init(&context, REAPER_PLATFORM_CAP_CLOCK | REAPER_PLATFORM_CAP_FILESYSTEM_READ |
        REAPER_PLATFORM_CAP_GPU, 1024u, 4u, mock_dispatch, &host) == REAPER_PLATFORM_OK);
    memset(&request, 0, sizeof request); memset(&response, 0, sizeof response);
    request.operation = REAPER_PLATFORM_OP_FILE_OPEN_READ;
    assert(reaper_platform_call(&context, &request, &response) == REAPER_PLATFORM_OK && response.handle != 0u);
    file_handle = response.handle;
    /* Process-level write permission must not upgrade a read-only handle. */
    memset(&request, 0, sizeof request); memset(&response, 0, sizeof response);
    request.operation = REAPER_PLATFORM_OP_FILE_WRITE; request.handle = file_handle;
    assert(reaper_platform_call(&context, &request, &response) == REAPER_PLATFORM_PERMISSION_DENIED);
    memset(&request, 0, sizeof request); memset(&response, 0, sizeof response);
    request.operation = REAPER_PLATFORM_OP_FILE_READ; request.handle = file_handle;
    response.output = output; response.output_capacity = sizeof output;
    assert(reaper_platform_call(&context, &request, &response) == REAPER_PLATFORM_OK);
    assert(host.last_seen_handle == 101u && response.output_size == 2u && memcmp(output, "ok", 2u) == 0);
    memset(&request, 0, sizeof request); memset(&response, 0, sizeof response);
    request.operation = REAPER_PLATFORM_OP_PROCESS_SPAWN;
    assert(reaper_platform_call(&context, &request, &response) == REAPER_PLATFORM_PERMISSION_DENIED && host.dispatch_count == 2u);
    assert(reaper_platform_close(&context, file_handle) == REAPER_PLATFORM_OK && host.close_count == 1u);
    memset(&request, 0, sizeof request); memset(&response, 0, sizeof response);
    request.operation = REAPER_PLATFORM_OP_FILE_READ; request.handle = file_handle;
    assert(reaper_platform_call(&context, &request, &response) == REAPER_PLATFORM_STALE_HANDLE);
    memset(&request, 0, sizeof request); memset(&response, 0, sizeof response);
    request.operation = REAPER_PLATFORM_OP_CLOCK_MONOTONIC;
    assert(reaper_platform_call(&context, &request, &response) == REAPER_PLATFORM_OK && response.value == UINT64_C(123456));
    memset(&request, 0, sizeof request); memset(&response, 0, sizeof response);
    request.operation = REAPER_PLATFORM_OP_FILE_OPEN_READ;
    assert(reaper_platform_call(&context, &request, &response) == REAPER_PLATFORM_OK);
    file_handle = response.handle; host.force_overflow = 1;
    memset(&request, 0, sizeof request); memset(&response, 0, sizeof response);
    request.operation = REAPER_PLATFORM_OP_FILE_READ; request.handle = file_handle;
    response.output = output; response.output_capacity = sizeof output;
    assert(reaper_platform_call(&context, &request, &response) == REAPER_PLATFORM_OUTPUT_OVERFLOW);
    host.force_overflow = 0;
    assert(reaper_platform_close(&context, file_handle) == REAPER_PLATFORM_OK);
    assert(reaper_platform_get_metrics(&context, &metrics) == REAPER_PLATFORM_OK);
    assert(metrics.calls_denied == 1u && metrics.open_handles == 0u && metrics.calls_total >= 5u);
    assert(strcmp(reaper_platform_status_name(REAPER_PLATFORM_OK), "ok") == 0);
    assert(strcmp(reaper_platform_operation_name(REAPER_PLATFORM_OP_GPU_SUBMIT), "gpu.submit") == 0);
    return 0;
}
