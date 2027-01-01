#include "reaper/provider_transport.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    unsigned char request[256];
    size_t request_size;
    size_t expected_request_size;
    unsigned char response[256];
    size_t response_size;
    size_t response_offset;
    uint64_t now_ns;
    int cancelled;
    int force_oversize_response;
    unsigned waits;
} MockChannel;

static void prepare_response(MockChannel *mock) {
    static const char payload[] =
        "{\"schema\":\"vhs.module-result.v1\",\"request_id\":\"req-1\",\"ok\":true,\"result\":42}";
    uint32_t length = (uint32_t)(sizeof(payload) - 1U);
    mock->response[0] = (unsigned char)((length >> 24U) & 0xFFU);
    mock->response[1] = (unsigned char)((length >> 16U) & 0xFFU);
    mock->response[2] = (unsigned char)((length >> 8U) & 0xFFU);
    mock->response[3] = (unsigned char)(length & 0xFFU);
    if (mock->force_oversize_response != 0) {
        mock->response[0] = 0U;
        mock->response[1] = 0U;
        mock->response[2] = 1U;
        mock->response[3] = 0U;
        mock->response_size = 4U;
        return;
    }
    memcpy(mock->response + 4U, payload, sizeof(payload) - 1U);
    mock->response_size = 4U + sizeof(payload) - 1U;
}

static ReaperProviderIoStatus mock_write(
    void *context, const void *bytes, size_t byte_count, size_t *written
) {
    MockChannel *mock = (MockChannel *)context;
    size_t amount = byte_count > 3U ? 3U : byte_count;
    assert(mock != NULL);
    assert(bytes != NULL);
    assert(written != NULL);
    if (mock->request_size + amount > sizeof mock->request) {
        return REAPER_PROVIDER_IO_FAILED;
    }
    memcpy(mock->request + mock->request_size, bytes, amount);
    mock->request_size += amount;
    *written = amount;
    if (mock->request_size == mock->expected_request_size) prepare_response(mock);
    return REAPER_PROVIDER_IO_READY;
}

static ReaperProviderIoStatus mock_read(
    void *context, void *bytes, size_t byte_capacity, size_t *read_bytes
) {
    MockChannel *mock = (MockChannel *)context;
    size_t remaining;
    size_t amount;
    assert(mock != NULL);
    assert(bytes != NULL);
    assert(read_bytes != NULL);
    if (mock->response_offset >= mock->response_size) {
        return REAPER_PROVIDER_IO_WOULD_BLOCK;
    }
    remaining = mock->response_size - mock->response_offset;
    amount = remaining < byte_capacity ? remaining : byte_capacity;
    if (amount > 2U) amount = 2U;
    memcpy(bytes, mock->response + mock->response_offset, amount);
    mock->response_offset += amount;
    *read_bytes = amount;
    return REAPER_PROVIDER_IO_READY;
}

static ReaperProviderWaitStatus mock_wait(
    void *context, uint32_t events, uint64_t deadline
) {
    MockChannel *mock = (MockChannel *)context;
    assert(mock != NULL);
    assert(events == REAPER_PROVIDER_IO_READABLE ||
           events == REAPER_PROVIDER_IO_WRITABLE);
    ++mock->waits;
    if (mock->cancelled != 0) return REAPER_PROVIDER_WAIT_CANCELLED;
    if (mock->now_ns >= deadline) return REAPER_PROVIDER_WAIT_TIMEOUT;
    return REAPER_PROVIDER_WAIT_READY;
}

static uint64_t mock_now(void *context) {
    return ((MockChannel *)context)->now_ns;
}

static int mock_cancelled(void *context) {
    return ((MockChannel *)context)->cancelled;
}

static void mock_cancel(void *context) {
    ((MockChannel *)context)->cancelled = 1;
}

static ReaperProviderChannelV1 make_channel(MockChannel *mock) {
    ReaperProviderChannelV1 channel = {0};
    channel.abi_version = REAPER_PROVIDER_TRANSPORT_ABI_VERSION;
    channel.struct_size = (uint32_t)sizeof(channel);
    channel.context = mock;
    channel.write_nonblocking = mock_write;
    channel.read_nonblocking = mock_read;
    channel.wait_ready = mock_wait;
    channel.monotonic_now_ns = mock_now;
    channel.is_cancelled = mock_cancelled;
    channel.cancel = mock_cancel;
    return channel;
}

static void test_fragmented_roundtrip(void) {
    static const char request[] =
        "{\"schema\":\"vhs.module-call.v1\",\"request_id\":\"req-1\",\"function_id\":\"ping\"}";
    static const char expected[] =
        "{\"schema\":\"vhs.module-result.v1\",\"request_id\":\"req-1\",\"ok\":true,\"result\":42}";
    MockChannel mock = {0};
    ReaperProviderChannelV1 channel = make_channel(&mock);
    char response[128] = {0};
    size_t response_size = 0U;
    ReaperProviderTransportStatus status;

    mock.now_ns = UINT64_C(100);
    mock.expected_request_size = 4U + sizeof(request) - 1U;
    status = reaper_provider_transport_exchange_v1(
        &channel, UINT64_C(100000), request, sizeof(request) - 1U,
        response, sizeof(response), 128U, &response_size
    );
    assert(status == REAPER_PROVIDER_TRANSPORT_OK);
    assert(response_size == sizeof(expected) - 1U);
    assert(memcmp(response, expected, response_size) == 0);
    assert(mock.request_size == mock.expected_request_size);
    assert(mock.waits == 0U);
}

static void test_timeout_and_cancellation(void) {
    static const char request[] = "{\"schema\":\"vhs.module-call.v1\"}";
    MockChannel mock = {0};
    ReaperProviderChannelV1 channel = make_channel(&mock);
    char response[128];
    size_t response_size = 77U;

    mock.now_ns = UINT64_C(500);
    assert(reaper_provider_transport_exchange_v1(
        &channel, UINT64_C(500), request, sizeof(request) - 1U,
        response, sizeof(response), 128U, &response_size
    ) == REAPER_PROVIDER_TRANSPORT_TIMEOUT);
    assert(response_size == 0U);
    assert(mock.cancelled == 1);

    memset(&mock, 0, sizeof(mock));
    channel = make_channel(&mock);
    mock.now_ns = UINT64_C(1);
    mock.cancelled = 1;
    assert(reaper_provider_transport_exchange_v1(
        &channel, UINT64_C(1000), request, sizeof(request) - 1U,
        response, sizeof(response), 128U, &response_size
    ) == REAPER_PROVIDER_TRANSPORT_CANCELLED);
    assert(mock.cancelled == 1);
}

static void test_frame_limit_and_bad_channel(void) {
    static const char request[] = "{\"schema\":\"vhs.module-call.v1\"}";
    MockChannel mock = {0};
    ReaperProviderChannelV1 channel = make_channel(&mock);
    char response[128];
    size_t response_size = 0U;

    mock.now_ns = UINT64_C(1);
    mock.expected_request_size = 4U + sizeof(request) - 1U;
    mock.force_oversize_response = 1;
    assert(reaper_provider_transport_exchange_v1(
        &channel, UINT64_C(10000), request, sizeof(request) - 1U,
        response, sizeof(response), 64U, &response_size
    ) == REAPER_PROVIDER_TRANSPORT_FRAME_LIMIT);
    assert(mock.cancelled == 1);

    channel.read_nonblocking = NULL;
    assert(reaper_provider_transport_exchange_v1(
        &channel, UINT64_C(10000), request, sizeof(request) - 1U,
        response, sizeof(response), 64U, &response_size
    ) == REAPER_PROVIDER_TRANSPORT_INVALID_ARGUMENT);
}

int main(void) {
    test_fragmented_roundtrip();
    test_timeout_and_cancellation();
    test_frame_limit_and_bad_channel();
    puts("Reaper local provider transport v1: PASS");
    return 0;
}
