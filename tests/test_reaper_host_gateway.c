#include "reaper/host_gateway.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct MockHost {
    uint64_t next_host_handle;
    uint32_t dispatch_count;
    uint32_t close_count;
    uint32_t last_operation;
    uint64_t last_handle;
} MockHost;

static ReaperPlatformStatus mock_dispatch(
    void *userdata,
    const ReaperPlatformRequest *request,
    ReaperPlatformResponse *response
) {
    MockHost *host = (MockHost *)userdata;
    assert(host != NULL);
    assert(request != NULL);
    assert(response != NULL);
    ++host->dispatch_count;
    host->last_operation = request->operation;
    host->last_handle = request->handle;

    if (request->operation == REAPER_PLATFORM_OP_HANDLE_CLOSE) {
        ++host->close_count;
        return REAPER_PLATFORM_OK;
    }
    if (request->operation == REAPER_PLATFORM_OP_FILE_OPEN_READ ||
        request->operation == REAPER_PLATFORM_OP_FILE_OPEN_WRITE ||
        request->operation == REAPER_PLATFORM_OP_DATABASE_OPEN ||
        request->operation == REAPER_PLATFORM_OP_DATABASE_PREPARE) {
        response->value = ++host->next_host_handle;
        return REAPER_PLATFORM_OK;
    }
    if (request->operation == REAPER_PLATFORM_OP_FILE_READ) {
        static const uint8_t bytes[] = { 0U, 1U, 127U, 255U };
        assert(response->output_capacity >= sizeof bytes);
        memcpy(response->output, bytes, sizeof bytes);
        response->output_size = (uint32_t)sizeof bytes;
        return REAPER_PLATFORM_OK;
    }
    return REAPER_PLATFORM_OK;
}

static void init_response(ReaperHostGatewayResponseV1 *response, void *output, size_t capacity) {
    memset(response, 0, sizeof(*response));
    response->output = output;
    response->output_capacity = capacity;
}

static void init_request(
    ReaperHostGatewayRequestV1 *request,
    const char *operation,
    uint64_t request_id,
    uint64_t effects,
    uint32_t timeout_ms
) {
    memset(request, 0, sizeof(*request));
    request->abi_version = REAPER_HOST_GATEWAY_ABI_VERSION;
    request->struct_size = (uint32_t)sizeof(*request);
    request->operation = operation;
    request->operation_bytes = strlen(operation);
    request->request_id = request_id;
    request->runtime_profile = REAPER_HOST_PROFILE_HOSTED;
    request->timeout_ms = timeout_ms;
    request->declared_effects = effects;
}

int main(void) {
    const uint64_t platform_caps =
        REAPER_PLATFORM_CAP_FILESYSTEM_READ |
        REAPER_PLATFORM_CAP_FILESYSTEM_WRITE |
        REAPER_PLATFORM_CAP_DATABASE |
        REAPER_PLATFORM_CAP_NETWORK |
        REAPER_PLATFORM_CAP_HTTPS |
        REAPER_PLATFORM_CAP_CRYPTO |
        REAPER_PLATFORM_CAP_ARCHIVE;
    const uint64_t effects =
        REAPER_HOST_EFFECT_FILESYSTEM_READ |
        REAPER_HOST_EFFECT_FILESYSTEM_WRITE |
        REAPER_HOST_EFFECT_FILESYSTEM_METADATA |
        REAPER_HOST_EFFECT_FILESYSTEM_RENAME |
        REAPER_HOST_EFFECT_FILESYSTEM_STAGE |
        REAPER_HOST_EFFECT_FILESYSTEM_INSTALL |
        REAPER_HOST_EFFECT_RESOURCE_ACQUIRE |
        REAPER_HOST_EFFECT_RESOURCE_BORROW |
        REAPER_HOST_EFFECT_RESOURCE_RELEASE |
        REAPER_HOST_EFFECT_BLOCKING_IO |
        REAPER_HOST_EFFECT_DATABASE_READ |
        REAPER_HOST_EFFECT_DATABASE_QUERY |
        REAPER_HOST_EFFECT_DATABASE_OPEN |
        REAPER_HOST_EFFECT_DATABASE_WRITE |
        REAPER_HOST_EFFECT_DATABASE_TRANSACTION |
        REAPER_HOST_EFFECT_NETWORK_CONNECT |
        REAPER_HOST_EFFECT_NETWORK_SEND |
        REAPER_HOST_EFFECT_NETWORK_RECEIVE |
        REAPER_HOST_EFFECT_CRYPTO_HASH;
    const uint64_t capabilities =
        REAPER_HOST_CAP_FILESYSTEM_READ |
        REAPER_HOST_CAP_FILESYSTEM_WRITE |
        REAPER_HOST_CAP_FILESYSTEM_METADATA |
        REAPER_HOST_CAP_FILESYSTEM_RENAME |
        REAPER_HOST_CAP_FILESYSTEM_ROOTED |
        REAPER_HOST_CAP_FILESYSTEM_STAGE |
        REAPER_HOST_CAP_FILESYSTEM_INSTALL |
        REAPER_HOST_CAP_RESOURCE_ACQUIRE |
        REAPER_HOST_CAP_RESOURCE_BORROW |
        REAPER_HOST_CAP_RESOURCE_RELEASE |
        REAPER_HOST_CAP_DATABASE_OPEN |
        REAPER_HOST_CAP_DATABASE_QUERY |
        REAPER_HOST_CAP_DATABASE_TRANSACTION |
        REAPER_HOST_CAP_NETWORK_CONNECT |
        REAPER_HOST_CAP_NETWORK_SEND |
        REAPER_HOST_CAP_NETWORK_RECEIVE |
        REAPER_HOST_CAP_INSTALLER_VERIFY;
    MockHost host = { 100U, 0U, 0U, 0U, 0U };
    ReaperPlatformContext platform;
    ReaperHostGatewayGrantV1 grant = {
        REAPER_HOST_GATEWAY_ABI_VERSION,
        (uint32_t)sizeof(ReaperHostGatewayGrantV1),
        UINT64_C(101),
        effects,
        capabilities,
        REAPER_HOST_ADAPTER_FILESYSTEM | REAPER_HOST_ADAPTER_SQLITE |
            REAPER_HOST_ADAPTER_HTTPS | REAPER_HOST_ADAPTER_CRYPTO,
        REAPER_HOST_PROFILE_HOSTED | REAPER_HOST_PROFILE_SIMULATOR,
        60000U,
        4096U
    };
    ReaperHostGatewayRequestV1 request;
    ReaperHostGatewayResponseV1 response;
    uint8_t output[16] = { 0U };
    const char path_payload[] = "project-data\0logs\0app.log";

    assert(reaper_platform_init(
        &platform, platform_caps, 4096U, 16U, mock_dispatch, &host
    ) == REAPER_PLATFORM_OK);

    /* Read-only open creates a generation-protected platform handle. */
    init_request(&request, "fs.open.read", 1U,
        REAPER_HOST_EFFECT_FILESYSTEM_READ | REAPER_HOST_EFFECT_RESOURCE_ACQUIRE, 5000U);
    request.payload = path_payload;
    request.payload_bytes = sizeof(path_payload) - 1U;
    init_response(&response, output, sizeof output);
    assert(reaper_host_gateway_call_v1(&platform, &grant, &request, &response) == REAPER_HOST_GATEWAY_OK);
    assert(response.handle != 0U);
    const uint64_t read_handle = response.handle;

    /* The process has write rights, but the read-only resource handle does not. */
    init_request(&request, "fs.write.block", 2U,
        REAPER_HOST_EFFECT_FILESYSTEM_WRITE | REAPER_HOST_EFFECT_RESOURCE_BORROW |
            REAPER_HOST_EFFECT_BLOCKING_IO, 5000U);
    request.platform_handle = read_handle;
    request.payload = output;
    request.payload_bytes = 4U;
    init_response(&response, output, sizeof output);
    assert(reaper_host_gateway_call_v1(&platform, &grant, &request, &response) == REAPER_HOST_GATEWAY_PLATFORM_FAILURE);
    assert(response.platform_status == REAPER_PLATFORM_PERMISSION_DENIED);

    /* A write-open handle admits writes and remains non-readable by default. */
    init_request(&request, "fs.open.atomic_write", 3U,
        REAPER_HOST_EFFECT_FILESYSTEM_WRITE | REAPER_HOST_EFFECT_RESOURCE_ACQUIRE, 5000U);
    request.payload = path_payload;
    request.payload_bytes = sizeof(path_payload) - 1U;
    init_response(&response, output, sizeof output);
    assert(reaper_host_gateway_call_v1(&platform, &grant, &request, &response) == REAPER_HOST_GATEWAY_OK);
    const uint64_t write_handle = response.handle;
    assert(write_handle != 0U);

    init_request(&request, "fs.write.block", 4U,
        REAPER_HOST_EFFECT_FILESYSTEM_WRITE | REAPER_HOST_EFFECT_RESOURCE_BORROW |
            REAPER_HOST_EFFECT_BLOCKING_IO, 5000U);
    request.platform_handle = write_handle;
    request.payload = output;
    request.payload_bytes = 4U;
    init_response(&response, output, sizeof output);
    assert(reaper_host_gateway_call_v1(&platform, &grant, &request, &response) == REAPER_HOST_GATEWAY_OK);

    /* A SQLite prepare call consumes one DB_CONN handle and returns a DB_STMT handle. */
    init_request(&request, "db.open", 5U,
        REAPER_HOST_EFFECT_DATABASE_READ | REAPER_HOST_EFFECT_RESOURCE_ACQUIRE, 5000U);
    request.payload = path_payload;
    request.payload_bytes = sizeof(path_payload) - 1U;
    init_response(&response, output, sizeof output);
    assert(reaper_host_gateway_call_v1(&platform, &grant, &request, &response) == REAPER_HOST_GATEWAY_OK);
    const uint64_t connection = response.handle;
    assert(connection != 0U);

    init_request(&request, "db.prepare", 6U, REAPER_HOST_EFFECT_DATABASE_READ, 5000U);
    request.platform_handle = connection;
    request.payload = "SELECT id FROM users";
    request.payload_bytes = strlen((const char *)request.payload);
    init_response(&response, output, sizeof output);
    assert(reaper_host_gateway_call_v1(&platform, &grant, &request, &response) == REAPER_HOST_GATEWAY_OK);
    const uint64_t statement = response.handle;
    assert(statement != 0U);
    assert(host.last_operation == REAPER_PLATFORM_OP_DATABASE_PREPARE);
    assert(host.last_handle != 0U);

    init_request(&request, "db.finalize", 7U, REAPER_HOST_EFFECT_RESOURCE_RELEASE, 5000U);
    request.platform_handle = statement;
    init_response(&response, output, sizeof output);
    assert(reaper_host_gateway_call_v1(&platform, &grant, &request, &response) == REAPER_HOST_GATEWAY_OK);
    assert(response.handle == 0U);
    assert(host.last_operation == REAPER_PLATFORM_OP_DATABASE_FINALIZE);

    /* The statement handle is now stale, even if copied by the caller. */
    init_request(&request, "db.step", 8U, REAPER_HOST_EFFECT_DATABASE_READ, 5000U);
    request.platform_handle = statement;
    init_response(&response, output, sizeof output);
    assert(reaper_host_gateway_call_v1(&platform, &grant, &request, &response) == REAPER_HOST_GATEWAY_PLATFORM_FAILURE);
    assert(response.platform_status == REAPER_PLATFORM_STALE_HANDLE);

    /* Fail-closed checks happen before any platform callback. */
    {
        const uint32_t before = host.dispatch_count;
        ReaperHostGatewayGrantV1 no_sqlite = grant;
        no_sqlite.adapters &= ~REAPER_HOST_ADAPTER_SQLITE;
        init_request(&request, "db.open", 9U,
            REAPER_HOST_EFFECT_DATABASE_READ | REAPER_HOST_EFFECT_RESOURCE_ACQUIRE, 5000U);
        request.payload = path_payload;
        request.payload_bytes = sizeof(path_payload) - 1U;
        init_response(&response, output, sizeof output);
        assert(reaper_host_gateway_call_v1(&platform, &no_sqlite, &request, &response) ==
            REAPER_HOST_GATEWAY_ADAPTER_UNAVAILABLE);

        ReaperHostGatewayGrantV1 no_root = grant;
        no_root.capabilities &= ~REAPER_HOST_CAP_FILESYSTEM_ROOTED;
        init_request(&request, "fs.open.read", 10U,
            REAPER_HOST_EFFECT_FILESYSTEM_READ | REAPER_HOST_EFFECT_RESOURCE_ACQUIRE, 5000U);
        request.payload = path_payload;
        request.payload_bytes = sizeof(path_payload) - 1U;
        init_response(&response, output, sizeof output);
        assert(reaper_host_gateway_call_v1(&platform, &no_root, &request, &response) ==
            REAPER_HOST_GATEWAY_CAPABILITY_DENIED);

        init_request(&request, "db.open", 11U, 0U, 5000U);
        request.payload = path_payload;
        request.payload_bytes = sizeof(path_payload) - 1U;
        init_response(&response, output, sizeof output);
        assert(reaper_host_gateway_call_v1(&platform, &grant, &request, &response) ==
            REAPER_HOST_GATEWAY_EFFECT_DENIED);

        init_request(&request, "db.open", 12U,
            REAPER_HOST_EFFECT_DATABASE_READ | REAPER_HOST_EFFECT_RESOURCE_ACQUIRE, 60001U);
        request.payload = path_payload;
        request.payload_bytes = sizeof(path_payload) - 1U;
        init_response(&response, output, sizeof output);
        assert(reaper_host_gateway_call_v1(&platform, &grant, &request, &response) ==
            REAPER_HOST_GATEWAY_TIMEOUT_DENIED);

        init_request(&request, "db.open", 13U,
            REAPER_HOST_EFFECT_DATABASE_READ | REAPER_HOST_EFFECT_RESOURCE_ACQUIRE, 5000U);
        request.runtime_profile = REAPER_HOST_PROFILE_KERNEL;
        request.payload = path_payload;
        request.payload_bytes = sizeof(path_payload) - 1U;
        init_response(&response, output, sizeof output);
        assert(reaper_host_gateway_call_v1(&platform, &grant, &request, &response) ==
            REAPER_HOST_GATEWAY_PROFILE_DENIED);

        init_request(&request, "network.unregistered", 14U, 0U, 5000U);
        init_response(&response, output, sizeof output);
        assert(reaper_host_gateway_call_v1(&platform, &grant, &request, &response) ==
            REAPER_HOST_GATEWAY_UNKNOWN_OPERATION);
        assert(host.dispatch_count == before);
    }

    assert(reaper_platform_close(&platform, read_handle) == REAPER_PLATFORM_OK);
    assert(reaper_platform_close(&platform, write_handle) == REAPER_PLATFORM_OK);
    init_request(&request, "db.close", 15U, REAPER_HOST_EFFECT_RESOURCE_RELEASE, 5000U);
    request.platform_handle = connection;
    init_response(&response, output, sizeof output);
    assert(reaper_host_gateway_call_v1(&platform, &grant, &request, &response) == REAPER_HOST_GATEWAY_OK);
    init_request(&request, "db.tx.begin", 16U,
        REAPER_HOST_EFFECT_DATABASE_TRANSACTION | REAPER_HOST_EFFECT_DATABASE_WRITE, 5000U);
    request.platform_handle = connection;
    init_response(&response, output, sizeof output);
    assert(reaper_host_gateway_call_v1(&platform, &grant, &request, &response) == REAPER_HOST_GATEWAY_PLATFORM_FAILURE);
    assert(response.platform_status == REAPER_PLATFORM_STALE_HANDLE);
    puts("Reaper host gateway ABI v1: PASS");
    return 0;
}
