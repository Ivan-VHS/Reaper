#include "reaper/engine_online.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    unsigned calls;
    unsigned resolve_calls;
    unsigned socket_calls;
    unsigned connect_calls;
    unsigned send_calls;
    unsigned receive_calls;
    unsigned shutdown_calls;
    uint64_t receive_sequence;
    uint64_t sent_sequence;
    int fail_connect;
    char sent_payload[32];
    size_t sent_payload_size;
} FakeOnlineHost;

static void write_handle(void *output, size_t capacity, size_t *output_size,
                         uint64_t value) {
    ReaperEngineOnlineHostHandle handle;
    assert(capacity >= sizeof(handle));
    handle.abi_version = REAPER_ENGINE_ONLINE_ABI_VERSION;
    handle.struct_size = (uint32_t)sizeof(handle);
    handle.value = value;
    (void)memcpy(output, &handle, sizeof(handle));
    *output_size = sizeof(handle);
}

static int fake_online_dispatch(void *context, ReaperSystemOperation operation,
                                const void *input, size_t input_size,
                                void *output, size_t output_capacity,
                                size_t *output_size) {
    FakeOnlineHost *fake = (FakeOnlineHost *)context;
    fake->calls += 1U;
    *output_size = 0U;

    switch (operation) {
        case REAPER_SYSTEM_NET_RESOLVE: {
            const ReaperEngineOnlineEndpoint *endpoint =
                (const ReaperEngineOnlineEndpoint *)input;
            assert(input_size == sizeof(*endpoint));
            assert(endpoint->secure_transport == 1U);
            assert(strcmp(endpoint->host, "online.example") == 0);
            fake->resolve_calls += 1U;
            write_handle(output, output_capacity, output_size, UINT64_C(0x11));
            return 0;
        }
        case REAPER_SYSTEM_NET_SOCKET_OPEN: {
            const ReaperEngineOnlineSocketOpenRequest *request =
                (const ReaperEngineOnlineSocketOpenRequest *)input;
            assert(input_size == sizeof(*request));
            assert(request->secure_transport == 1U);
            assert(request->protocol == (uint32_t)REAPER_ENGINE_ONLINE_PROTOCOL_QUIC);
            fake->socket_calls += 1U;
            write_handle(output, output_capacity, output_size, UINT64_C(0x22));
            return 0;
        }
        case REAPER_SYSTEM_NET_CONNECT: {
            const ReaperEngineOnlineConnectRequest *request =
                (const ReaperEngineOnlineConnectRequest *)input;
            assert(input_size == sizeof(*request));
            assert(request->address_handle == UINT64_C(0x11));
            assert(request->socket_handle == UINT64_C(0x22));
            assert(request->secure_transport == 1U);
            fake->connect_calls += 1U;
            if (fake->fail_connect) return -1;
            write_handle(output, output_capacity, output_size, UINT64_C(0x33));
            return 0;
        }
        case REAPER_SYSTEM_NET_SEND: {
            const ReaperEngineOnlineSendRequest *request =
                (const ReaperEngineOnlineSendRequest *)input;
            assert(input_size == sizeof(*request) + (size_t)request->payload_size);
            assert(request->handle == UINT64_C(0x33));
            assert(request->sequence == 1U);
            fake->sent_sequence = request->sequence;
            fake->sent_payload_size = (size_t)request->payload_size;
            assert(fake->sent_payload_size <= sizeof(fake->sent_payload));
            (void)memcpy(fake->sent_payload,
                         (const unsigned char *)input + sizeof(*request),
                         fake->sent_payload_size);
            fake->send_calls += 1U;
            return 0;
        }
        case REAPER_SYSTEM_NET_RECEIVE: {
            const ReaperEngineOnlineReceiveRequest *request =
                (const ReaperEngineOnlineReceiveRequest *)input;
            ReaperEngineOnlineFrameHeader frame;
            static const char reply[] = "pong";
            size_t total = sizeof(frame) + sizeof(reply) - 1U;
            assert(input_size == sizeof(*request));
            assert(request->handle == UINT64_C(0x33));
            assert(output_capacity >= total);
            frame.abi_version = REAPER_ENGINE_ONLINE_ABI_VERSION;
            frame.struct_size = (uint32_t)sizeof(frame);
            frame.sequence = fake->receive_sequence;
            frame.payload_size = (uint32_t)(sizeof(reply) - 1U);
            frame.flags = 0U;
            (void)memcpy(output, &frame, sizeof(frame));
            (void)memcpy((unsigned char *)output + sizeof(frame), reply, sizeof(reply) - 1U);
            *output_size = total;
            fake->receive_calls += 1U;
            return 0;
        }
        case REAPER_SYSTEM_NET_SHUTDOWN: {
            const ReaperEngineOnlineHandleRequest *request =
                (const ReaperEngineOnlineHandleRequest *)input;
            assert(input_size == sizeof(*request));
            assert(request->handle == UINT64_C(0x33) ||
                   request->handle == UINT64_C(0x22));
            fake->shutdown_calls += 1U;
            return 0;
        }
        default:
            return -1;
    }
}

static ReaperSystemHost make_host(FakeOnlineHost *fake, uint64_t capabilities) {
    ReaperSystemHost host;
    host.abi_version = REAPER_SYSTEM_ABI_VERSION;
    host.struct_size = (uint32_t)sizeof(host);
    host.granted_capabilities = capabilities;
    host.context = fake;
    host.dispatch = fake_online_dispatch;
    return host;
}

static ReaperEngineOnlineEndpoint make_endpoint(void) {
    ReaperEngineOnlineEndpoint endpoint;
    memset(&endpoint, 0, sizeof(endpoint));
    endpoint.abi_version = REAPER_ENGINE_ONLINE_ABI_VERSION;
    endpoint.struct_size = (uint32_t)sizeof(endpoint);
    (void)strcpy(endpoint.host, "online.example");
    endpoint.port = 443U;
    endpoint.protocol = (uint32_t)REAPER_ENGINE_ONLINE_PROTOCOL_QUIC;
    endpoint.secure_transport = 1U;
    endpoint.timeout_ms = 5000U;
    endpoint.max_packet_bytes = 4096U;
    return endpoint;
}

static void test_capabilities_fail_closed(void) {
    FakeOnlineHost fake = {0};
    ReaperSystemHost host = make_host(&fake, REAPER_SYSTEM_CAP_NETWORK);
    ReaperEngineOnlineRuntime runtime;
    ReaperSystemError error;
    assert(reaper_engine_online_runtime_init(&runtime, &host, 4096U, &error) ==
           REAPER_SYSTEM_ACCESS_DENIED);
    assert(fake.calls == 0U);
}

static void test_endpoint_policy(void) {
    ReaperEngineOnlineEndpoint endpoint = make_endpoint();
    ReaperSystemError error;
    assert(reaper_engine_online_endpoint_validate(&endpoint, &error) == REAPER_SYSTEM_OK);
    endpoint.secure_transport = 0U;
    assert(reaper_engine_online_endpoint_validate(&endpoint, &error) ==
           REAPER_SYSTEM_INVALID_ARGUMENT);
    endpoint = make_endpoint();
    memset(endpoint.host, 'x', sizeof(endpoint.host));
    assert(reaper_engine_online_endpoint_validate(&endpoint, &error) ==
           REAPER_SYSTEM_INVALID_ARGUMENT);
}

static void test_session_lifecycle_and_frames(void) {
    FakeOnlineHost fake = {0};
    ReaperSystemHost host = make_host(&fake, REAPER_SYSTEM_CAP_NETWORK |
                                             REAPER_SYSTEM_CAP_CRYPTO);
    ReaperEngineOnlineRuntime runtime;
    ReaperEngineOnlineEndpoint endpoint = make_endpoint();
    ReaperEngineOnlineSession session;
    ReaperSystemError error;
    static const char request[] = "ping";
    char response[16] = {0};
    size_t response_size = 0U;
    uint64_t response_sequence = 0U;

    fake.receive_sequence = 1U;
    assert(reaper_engine_online_runtime_init(&runtime, &host, 4096U, &error) ==
           REAPER_SYSTEM_OK);
    assert(reaper_engine_online_session_open(&runtime, &endpoint, &session, &error) ==
           REAPER_SYSTEM_OK);
    assert(session.active == 1U && session.handle == UINT64_C(0x33));
    assert(fake.resolve_calls == 1U && fake.socket_calls == 1U && fake.connect_calls == 1U);

    assert(reaper_engine_online_send(&runtime, &session, request, sizeof(request) - 1U,
                                     &error) == REAPER_SYSTEM_OK);
    assert(fake.sent_sequence == 1U && session.next_send_sequence == 2U);
    assert(fake.sent_payload_size == sizeof(request) - 1U);
    assert(memcmp(fake.sent_payload, request, sizeof(request) - 1U) == 0);

    assert(reaper_engine_online_receive(&runtime, &session, response, sizeof(response),
                                        &response_size, &response_sequence, &error) ==
           REAPER_SYSTEM_OK);
    assert(response_size == 4U && response_sequence == 1U);
    assert(memcmp(response, "pong", 4U) == 0);
    assert(session.last_receive_sequence == 1U);

    /* Duplicate inbound sequence must fail closed without advancing session state. */
    assert(reaper_engine_online_receive(&runtime, &session, response, sizeof(response),
                                        &response_size, &response_sequence, &error) ==
           REAPER_SYSTEM_HOST_CONTRACT_VIOLATION);
    assert(session.last_receive_sequence == 1U);

    assert(reaper_engine_online_session_close(&runtime, &session, &error) ==
           REAPER_SYSTEM_OK);
    assert(session.active == 0U && session.handle == 0U);
    assert(fake.shutdown_calls == 1U);
}

static void test_failed_connect_releases_socket(void) {
    FakeOnlineHost fake = {0};
    ReaperSystemHost host = make_host(&fake, REAPER_SYSTEM_CAP_NETWORK |
                                             REAPER_SYSTEM_CAP_CRYPTO);
    ReaperEngineOnlineRuntime runtime;
    ReaperEngineOnlineEndpoint endpoint = make_endpoint();
    ReaperEngineOnlineSession session;
    ReaperSystemError error;

    fake.fail_connect = 1;
    assert(reaper_engine_online_runtime_init(&runtime, &host, 4096U, &error) ==
           REAPER_SYSTEM_OK);
    assert(reaper_engine_online_session_open(&runtime, &endpoint, &session, &error) ==
           REAPER_SYSTEM_HOST_FAILURE);
    assert(fake.shutdown_calls == 1U);
    assert(session.active == 0U);
}

int main(void) {
    test_capabilities_fail_closed();
    test_endpoint_policy();
    test_session_lifecycle_and_frames();
    test_failed_connect_releases_socket();
    puts("native-engine-online:PASS");
    return 0;
}
