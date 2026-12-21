#include "reaper/intrinsics.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    size_t calls;
    ReaperSystemOperation last_operation;
} MockHost;

static int mock_dispatch(
    void *context,
    ReaperSystemOperation operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size
) {
    MockHost *mock = (MockHost *)context;
    const uint64_t timestamp = UINT64_C(123456789);

    (void)input;
    (void)input_size;
    if (mock == NULL || output_size == NULL ||
        operation != REAPER_SYSTEM_CLOCK_MONOTONIC_NS ||
        output == NULL || output_capacity < sizeof timestamp) {
        return -1;
    }
    mock->calls += 1U;
    mock->last_operation = operation;
    (void)memcpy(output, &timestamp, sizeof timestamp);
    *output_size = sizeof timestamp;
    return 0;
}

static ReaperIntrinsicRequest clock_request(void) {
    const ReaperIntrinsicRequest request = {
        "clock.now",
        0U,
        0U,
        REAPER_INTRINSIC_TARGET_HOSTED,
        REAPER_INTRINSIC_EFFECT_CLOCK,
        REAPER_INTRINSIC_CAP_CLOCK
    };
    return request;
}

static void authorized_clock_intrinsic_dispatches_once(void) {
    MockHost mock = { 0U, REAPER_SYSTEM_OP_INVALID };
    ReaperSystemHost host = {
        REAPER_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(ReaperSystemHost),
        REAPER_SYSTEM_CAP_CLOCK,
        &mock,
        mock_dispatch
    };
    ReaperIntrinsicRequest request = clock_request();
    ReaperIntrinsicError intrinsic_error;
    ReaperSystemError system_error;
    uint64_t result = 0U;
    size_t result_size = 99U;

    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, &result, sizeof result, &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_OK);
    assert(result == UINT64_C(123456789));
    assert(result_size == sizeof result);
    assert(mock.calls == 1U);
    assert(mock.last_operation == REAPER_SYSTEM_CLOCK_MONOTONIC_NS);
    assert(system_error.status == REAPER_SYSTEM_OK);
    assert(intrinsic_error.code == REAPER_INTRINSIC_OK);
}

static void host_capability_is_checked_after_intrinsic_authorization(void) {
    MockHost mock = { 0U, REAPER_SYSTEM_OP_INVALID };
    ReaperSystemHost host = {
        REAPER_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(ReaperSystemHost),
        0U,
        &mock,
        mock_dispatch
    };
    ReaperIntrinsicRequest request = clock_request();
    ReaperIntrinsicError intrinsic_error;
    ReaperSystemError system_error;
    uint64_t result = 0U;
    size_t result_size = 77U;

    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, &result, sizeof result, &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_HOST_FAILURE);
    assert(result_size == 0U);
    assert(mock.calls == 0U);
    assert(system_error.status == REAPER_SYSTEM_ACCESS_DENIED);
    assert(intrinsic_error.code == REAPER_INTRINSIC_HOST_FAILURE);
}

static void adapter_only_intrinsic_is_not_sent_to_host(void) {
    MockHost mock = { 0U, REAPER_SYSTEM_OP_INVALID };
    ReaperSystemHost host = {
        REAPER_SYSTEM_ABI_VERSION,
        (uint32_t)sizeof(ReaperSystemHost),
        REAPER_SYSTEM_CAP_FS_HANDLE,
        &mock,
        mock_dispatch
    };
    const ReaperIntrinsicRequest request = {
        "mem.alloc", 1U, 0U, REAPER_INTRINSIC_TARGET_HOSTED,
        REAPER_INTRINSIC_EFFECT_ALLOCATE | REAPER_INTRINSIC_EFFECT_MEMORY_WRITE,
        REAPER_INTRINSIC_CAP_MEMORY_ALLOC
    };
    ReaperIntrinsicError intrinsic_error;
    ReaperSystemError system_error;
    size_t result_size = 13U;

    assert(reaper_intrinsic_invoke_host(
        &request, &host, NULL, 0U, NULL, 0U, &result_size,
        &intrinsic_error, &system_error) == REAPER_INTRINSIC_NOT_EXECUTABLE);
    assert(result_size == 0U);
    assert(mock.calls == 0U);
}

int main(void) {
    authorized_clock_intrinsic_dispatches_once();
    host_capability_is_checked_after_intrinsic_authorization();
    adapter_only_intrinsic_is_not_sent_to_host();
    puts("intrinsic host dispatch: 3 test groups passed");
    return 0;
}
