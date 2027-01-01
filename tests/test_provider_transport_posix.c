#include "reaper/provider_transport.h"

#if !defined(_WIN32)
#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

typedef struct { int socket_fd; int failed; } ServerFixture;

static void put_u16_be(uint8_t *out, uint16_t value) {
    out[0] = (uint8_t)(value >> 8); out[1] = (uint8_t)value;
}
static void put_u32_be(uint8_t *out, uint32_t value) {
    out[0] = (uint8_t)(value >> 24); out[1] = (uint8_t)(value >> 16);
    out[2] = (uint8_t)(value >> 8); out[3] = (uint8_t)value;
}
static void put_u64_be(uint8_t *out, uint64_t value) {
    for (uint32_t i = 0U; i < 8U; ++i) out[i] = (uint8_t)(value >> (56U - i * 8U));
}
static uint32_t get_u32_be(const uint8_t *in) {
    return ((uint32_t)in[0] << 24) | ((uint32_t)in[1] << 16) |
           ((uint32_t)in[2] << 8) | (uint32_t)in[3];
}
static uint64_t get_u64_be(const uint8_t *in) {
    uint64_t value = 0U;
    for (uint32_t i = 0U; i < 8U; ++i) value = (value << 8) | (uint64_t)in[i];
    return value;
}
static int read_all(int fd, uint8_t *buffer, uint32_t size) {
    uint32_t offset = 0U;
    while (offset < size) {
        ssize_t n = read(fd, buffer + offset, (size_t)(size - offset));
        if (n <= 0) return 0;
        offset += (uint32_t)n;
    }
    return 1;
}
static int write_all(int fd, const uint8_t *buffer, uint32_t size) {
    uint32_t offset = 0U;
    while (offset < size) {
        ssize_t n = write(fd, buffer + offset, (size_t)(size - offset));
        if (n <= 0) return 0;
        offset += (uint32_t)n;
    }
    return 1;
}
static void *provider_server(void *opaque) {
    ServerFixture *fixture = (ServerFixture *)opaque;
    uint8_t request[REAPER_PROVIDER_REQUEST_HEADER_BYTES + 64U];
    uint8_t response[REAPER_PROVIDER_RESPONSE_HEADER_BYTES + 3U];
    uint32_t payload_size;
    uint64_t request_id;
    static const char revision[] = "0123456789abcdef0123456789abcdef01234567";
    if (!read_all(fixture->socket_fd, request, REAPER_PROVIDER_REQUEST_HEADER_BYTES)) {
        fixture->failed = 1; return NULL;
    }
    if (memcmp(request, "RPRQ", 4U) != 0) { fixture->failed = 1; return NULL; }
    payload_size = get_u32_be(request + 20U);
    if (payload_size > 64U || !read_all(fixture->socket_fd,
        request + REAPER_PROVIDER_REQUEST_HEADER_BYTES, payload_size)) {
        fixture->failed = 1; return NULL;
    }
    request_id = get_u64_be(request + 8U);
    memset(response, 0, sizeof response);
    memcpy(response, "RPRS", 4U);
    put_u16_be(response + 4U, 1U);
    put_u16_be(response + 6U, 0U);
    put_u64_be(response + 8U, request_id);
    put_u32_be(response + 16U, 3U);
    put_u64_be(response + 20U, 11U);
    put_u64_be(response + 28U, 128U);
    put_u32_be(response + 36U, 1U);
    memcpy(response + 40U, revision, sizeof revision);
    memcpy(response + REAPER_PROVIDER_RESPONSE_HEADER_BYTES, "IPC", 3U);
    if (!write_all(fixture->socket_fd, response, (uint32_t)sizeof response))
        fixture->failed = 1;
    return NULL;
}
static ReaperProviderStatus allow_request(const ReaperProviderRequestV1 *request, void *context) {
    (void)context;
    return request->required_permissions == REAPER_PROVIDER_PERMISSION_READ ?
        REAPER_PROVIDER_OK : REAPER_PROVIDER_PERMISSION_DENIED;
}
int main(void) {
    int sockets[2];
    pthread_t thread;
    ServerFixture server;
    ReaperProviderPosixStreamV1 channel;
    ReaperProviderHostV1 host;
    ReaperProviderRequestV1 request;
    ReaperProviderResultV1 result;
    uint8_t payload[] = {'r', 'p', 'r'};
    uint8_t output[16] = {0};
    uint8_t request_frame[REAPER_PROVIDER_REQUEST_HEADER_BYTES + 64U];
    uint8_t response_frame[REAPER_PROVIDER_RESPONSE_HEADER_BYTES + 64U];
    assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
    server.socket_fd = sockets[1]; server.failed = 0;
    assert(pthread_create(&thread, NULL, provider_server, &server) == 0);

    memset(&request, 0, sizeof request);
    request.struct_size = (uint32_t)sizeof request;
    request.protocol_version = REAPER_PROVIDER_TRANSPORT_ABI_V1;
    request.request_id = 9001U;
    memcpy(request.provider_id, "local.socket", sizeof "local.socket");
    memcpy(request.operation_id, "smoke.echo", sizeof "smoke.echo");
    memcpy(request.contract_id, "provider.echo", sizeof "provider.echo");
    memcpy(request.contract_version, "v1", sizeof "v1");
    memcpy(request.principal_id, "reaper-test", sizeof "reaper-test");
    memcpy(request.capability_id, "provider.echo.read", sizeof "provider.echo.read");
    request.required_permissions = REAPER_PROVIDER_PERMISSION_READ;
    request.payload = payload; request.payload_size = (uint32_t)sizeof payload;
    request.budget.max_request_bytes = 64U;
    request.budget.max_response_bytes = 64U;
    request.budget.max_work_units = 100U;
    request.budget.max_memory_bytes = 4096U;
    request.budget.max_open_handles = 4U;
    request.budget.timeout_ms = 3000U;

    channel.socket_fd = sockets[0];
    memset(&host, 0, sizeof host);
    host.struct_size = (uint32_t)sizeof host;
    host.authorize = allow_request;
    host.monotonic_now_ns = reaper_provider_posix_monotonic_now_ns;
    host.exchange = reaper_provider_posix_stream_exchange_v1;
    host.host_context = &channel;
    memset(&result, 0, sizeof result);
    result.struct_size = (uint32_t)sizeof result;
    result.protocol_version = REAPER_PROVIDER_TRANSPORT_ABI_V1;
    result.payload = output; result.payload_capacity = (uint32_t)sizeof output;

    assert(reaper_provider_transport_call_v1(&request, &result, &host,
        request_frame, (uint32_t)sizeof request_frame,
        response_frame, (uint32_t)sizeof response_frame) == REAPER_PROVIDER_OK);
    assert(result.payload_size == 3U && memcmp(output, "IPC", 3U) == 0);
    assert(result.request_id == 9001U && result.work_units == 11U);
    assert(pthread_join(thread, NULL) == 0);
    assert(server.failed == 0);
    close(sockets[0]); close(sockets[1]);
    puts("Reaper POSIX local-provider stream: socketpair round trip passed");
    return 0;
}
#endif
