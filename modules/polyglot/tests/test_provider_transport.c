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
    int force_mismatched_response_id;
    unsigned waits;
    unsigned blocked_writes;
    unsigned blocked_reads;
} MockChannel;

static void prepare_response(MockChannel *mock) {
    static const char payload[] =
        "{\\\"schema\\\":\\\"vhs.module-result.v1\\\",\\\"request_id\\\":\\\"req-1\\\",\\\"ok\\\":true,\\\"result\\\":42}";
    static const char mismatched_payload[] =
        "{\\\"schema\\\":\\\"vhs.module-result.v1\\\",\\\"request_id\\\":\\\"req-2\\\",\\\"ok\\\":true,\\\"result\\\":42}";
    const char *selected_payload = mock->force_mismatched_response_id != 0
        ? mismatched_payload : payload;
    size_t selected_length = strlen(selected_payload);
    uint32_t length = (uint32_t)selected_length;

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
    memcpy(mock->response + 4U, selected_payload, selected_length);
    mock->response_size = 4U + selected_length;
}

static ReaperProviderIoStatus mock_write(
    void *context, const void *bytes, size_t byte_count, size_t *written
) {
    MockChannel *mock = (MockChannel *)context;
    size_t amount = byte_count > 3U ? 3U : byte_count;
    assert(mock != NULL);
    assert(bytes != NULL);
    assert(written != NULL);
    if (mock->blocked_writes > 0U) {
        --mock->blocked_writes;
        *written = 0U;
        return REAPER_PROVIDER_IO_WOULD_BLOCK;
    }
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
    if (mock->blocked_reads > 0U) {
        --mock->blocked_reads;
        *read_bytes = 0U;
        return REAPER_PROVIDER_IO_WOULD_BLOCK;
    }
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
    mock.blocked_writes = 1U;
    mock.blocked_reads = 1U;
    mock.expected_request_size = 4U + sizeof(request) - 1U;
    status = reaper_provider_transport_exchange_v1(
        &channel, UINT64_C(100000), request, sizeof(request) - 1U,
        response, sizeof(response), 128U, &response_size
    );
    assert(status == REAPER_PROVIDER_TRANSPORT_OK);
    assert(response_size == sizeof(expected) - 1U);
    assert(memcmp(response, expected, response_size) == 0);
    assert(mock.request_size == mock.expected_request_size);
    assert(mock.waits == 2U);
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

static void test_reaper_polyglot_provider_dispatch(void) {
    static const char request_json[] =
        "{\"schema\":\"vhs.module-call.v1\",\"contract_id\":\"provider.ping\","
        "\"abi_version\":1,\"request_id\":\"req-1\",\"function_id\":\"ping\","
        "\"argument_types\":[],\"arguments\":[],\"result_type\":\"i64\","
        "\"ownership\":\"borrowed\",\"effects\":[],"
        "\"budget\":{\"memory_bytes\":4096,\"steps\":16,\"wall_time_ms\":1000}}";
    const char *runtime_ids[3] = {"dak", "ventusample", "sam"};
    MockChannel mocks[3] = {{0}};
    ReaperProviderChannelV1 channels[3];
    ReaperPolyglotProviderContextV1 contexts[3] = {{0}};
    ReaperPolyglotAdapterV1 adapter_storage[3] = {{0}};
    ReaperPolyglotRegistryV1 registry;
    ReaperPolyglotPolicyV1 policy = {0};
    ReaperPolyglotRequestV1 request = {0};
    char response[256];
    char diagnostic[REAPER_POLYGLOT_DIAGNOSTIC_BYTES];
    size_t response_size = 0U;
    size_t index;

    policy.abi_version = REAPER_POLYGLOT_ABI_VERSION;
    policy.struct_size = (uint32_t)sizeof(policy);
    policy.allowed_capabilities = REAPER_POLYGLOT_CAP_INSPECT;
    policy.max_request_bytes = 16384U;
    policy.max_response_bytes = 256U;
    policy.max_memory_bytes = 8192U;
    policy.max_steps = 100U;
    policy.max_wall_time_ms = 2000U;

    assert(reaper_polyglot_registry_init(
        &registry, adapter_storage, 3U, &policy,
        diagnostic, sizeof(diagnostic)
    ) == REAPER_POLYGLOT_OK);

    for (index = 0U; index < 3U; ++index) {
        channels[index] = make_channel(&mocks[index]);
        contexts[index].abi_version = REAPER_PROVIDER_TRANSPORT_ABI_VERSION;
        contexts[index].struct_size = (uint32_t)sizeof(contexts[index]);
        contexts[index].channel = &channels[index];
        contexts[index].max_frame_bytes = 256U;
        mocks[index].now_ns = UINT64_C(100);
        mocks[index].blocked_writes = 1U;
        mocks[index].blocked_reads = 1U;
        mocks[index].expected_request_size = 4U + sizeof(request_json) - 1U;

        adapter_storage[index].abi_version = REAPER_POLYGLOT_ABI_VERSION;
        adapter_storage[index].struct_size = (uint32_t)sizeof(adapter_storage[index]);
        (void)snprintf(adapter_storage[index].language_id,
                       sizeof(adapter_storage[index].language_id), "reaper");
        (void)snprintf(adapter_storage[index].runtime_id,
                       sizeof(adapter_storage[index].runtime_id), "%s", runtime_ids[index]);
        (void)snprintf(adapter_storage[index].runtime_version,
                       sizeof(adapter_storage[index].runtime_version), "1.0.0");
        adapter_storage[index].capabilities = REAPER_POLYGLOT_CAP_INSPECT;
        adapter_storage[index].verification = REAPER_POLYGLOT_ADAPTER_INSPECT_ONLY;
        adapter_storage[index].dispatch = reaper_polyglot_provider_dispatch_v1;
        adapter_storage[index].context = &contexts[index];
        assert(reaper_polyglot_register_adapter(
            &registry, &adapter_storage[index], diagnostic, sizeof(diagnostic)
        ) == REAPER_POLYGLOT_OK);
    }

    assert(reaper_polyglot_registry_seal(
        &registry, diagnostic, sizeof(diagnostic)
    ) == REAPER_POLYGLOT_OK);

    request.abi_version = REAPER_POLYGLOT_ABI_VERSION;
    request.struct_size = (uint32_t)sizeof(request);
    request.operation = REAPER_POLYGLOT_OPERATION_INSPECT;
    request.request_json = request_json;
    request.request_json_size = (uint64_t)(sizeof(request_json) - 1U);
    request.memory_budget_bytes = 4096U;
    request.step_budget = 16U;
    request.wall_time_ms = 1000U;

    for (index = 0U; index < 3U; ++index) {
        assert(reaper_polyglot_dispatch(
            &registry, "reaper", runtime_ids[index], &request,
            response, sizeof(response), &response_size,
            diagnostic, sizeof(diagnostic)
        ) == REAPER_POLYGLOT_OK);
        assert(response_size > 0U);
        assert(mocks[index].request_size == mocks[index].expected_request_size);
        assert(mocks[index].waits == 2U);
    }

    memset(&mocks[0], 0, sizeof(mocks[0]));
    channels[0] = make_channel(&mocks[0]);
    contexts[0].channel = &channels[0];
    mocks[0].now_ns = UINT64_C(100);
    mocks[0].expected_request_size = 4U + sizeof(request_json) - 1U;
    mocks[0].force_mismatched_response_id = 1;
    response_size = 99U;
    assert(reaper_polyglot_dispatch(
        &registry, "reaper", runtime_ids[0], &request,
        response, sizeof(response), &response_size,
        diagnostic, sizeof(diagnostic)
    ) == REAPER_POLYGLOT_ADAPTER_FAILURE);
    assert(response_size == 0U);
    assert(mocks[0].cancelled == 1);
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
    test_reaper_polyglot_provider_dispatch();
    puts("Reaper local provider transport v1: PASS");
    return 0;
}
