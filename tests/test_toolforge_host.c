#include "reaper/toolforge_host.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    size_t calls;
    ReaperSystemOperation last_operation;
} HostState;

static int fake_dispatch(
    void *context,
    ReaperSystemOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size
) {
    HostState *state = (HostState *)context;
    (void)input;
    (void)input_size;

    if (state == NULL || output_size == NULL) {
        return -1;
    }
    state->calls += 1U;
    state->last_operation = operation;
    *output_size = 0U;

    if (operation == REAPER_SYSTEM_FS_READ) {
        static const char payload[] = "toolforge";
        if (output == NULL || output_capacity < sizeof payload - 1U) {
            return -1;
        }
        memcpy(output, payload, sizeof payload - 1U);
        *output_size = sizeof payload - 1U;
    }
    return 0;
}

int main(void) {
    HostState state = {0U, REAPER_SYSTEM_OP_INVALID};
    ReaperSystemHost host = {
        REAPER_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(ReaperSystemHost),
        REAPER_SYSTEM_CAP_FS_READ,
        &state,
        fake_dispatch
    };
    ReaperSystemError error = {0};
    char output[16] = {0};
    size_t output_size = 0U;
    const ReaperToolforgeHostOperationInfo *info;

    assert(reaper_toolforge_host_operation_count() == 52U);
    info = reaper_toolforge_host_operation_find(REAPER_TOOLFORGE_HOST_FS_READ);
    assert(info != NULL && strcmp(info->name, "fs.read") == 0);
    assert(reaper_toolforge_host_operation_at(52U) == NULL);

    assert(reaper_toolforge_host_invoke(
        &host, REAPER_TOOLFORGE_HOST_FS_READ, NULL, 0U,
        output, sizeof output, &output_size, &error
    ) == REAPER_SYSTEM_OK);
    assert(output_size == 9U);
    assert(memcmp(output, "toolforge", 9U) == 0);
    assert(state.calls == 1U && state.last_operation == REAPER_SYSTEM_FS_READ);

    host.granted_capabilities = REAPER_SYSTEM_CAP_FS_HANDLE;
    output_size = 88U;
    assert(reaper_toolforge_host_invoke(
        &host, REAPER_TOOLFORGE_HOST_FS_READ, NULL, 0U,
        output, sizeof output, &output_size, &error
    ) == REAPER_SYSTEM_ACCESS_DENIED);
    assert(output_size == 0U && state.calls == 1U);

    assert(reaper_toolforge_host_invoke(
        &host, (ReaperToolforgeHostOperation)999, NULL, 0U,
        output, sizeof output, &output_size, &error
    ) == REAPER_SYSTEM_UNKNOWN_OPERATION);
    assert(output_size == 0U && state.calls == 1U);

    host.granted_capabilities = REAPER_SYSTEM_CAP_FS_READ;
    assert(reaper_toolforge_host_invoke(
        &host, REAPER_TOOLFORGE_HOST_FS_READ, NULL, 0U,
        output, REAPER_SYSTEM_MAX_IO_BYTES + 1U, &output_size, &error
    ) == REAPER_SYSTEM_IO_LIMIT);
    assert(state.calls == 1U);

    puts("Reaper Toolforge System Host tests passed.");
    return 0;
}
