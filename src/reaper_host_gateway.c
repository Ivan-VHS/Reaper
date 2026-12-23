#include "reaper/host_gateway.h"

#include <string.h>

typedef struct ReaperHostOperationInfo {
    const char *name;
    uint32_t platform_operation;
    uint64_t effects;
    uint64_t capabilities;
    uint32_t adapter;
    uint32_t profiles;
    uint32_t maximum_timeout_ms;
} ReaperHostOperationInfo;

#define HOSTED_PROFILES (REAPER_HOST_PROFILE_HOSTED | REAPER_HOST_PROFILE_SIMULATOR)
#define E_FS_READ (REAPER_HOST_EFFECT_FILESYSTEM_READ | REAPER_HOST_EFFECT_RESOURCE_ACQUIRE)
#define E_FS_WRITE (REAPER_HOST_EFFECT_FILESYSTEM_WRITE | REAPER_HOST_EFFECT_RESOURCE_ACQUIRE)
#define E_FS_READ_BLOCK (REAPER_HOST_EFFECT_FILESYSTEM_READ | REAPER_HOST_EFFECT_RESOURCE_BORROW | REAPER_HOST_EFFECT_BLOCKING_IO)
#define E_FS_WRITE_BLOCK (REAPER_HOST_EFFECT_FILESYSTEM_WRITE | REAPER_HOST_EFFECT_RESOURCE_BORROW | REAPER_HOST_EFFECT_BLOCKING_IO)
#define E_DB_OPEN (REAPER_HOST_EFFECT_DATABASE_READ | REAPER_HOST_EFFECT_RESOURCE_ACQUIRE)
#define E_DB_QUERY REAPER_HOST_EFFECT_DATABASE_READ
#define E_DB_RELEASE REAPER_HOST_EFFECT_RESOURCE_RELEASE
#define E_DB_TX (REAPER_HOST_EFFECT_DATABASE_TRANSACTION | REAPER_HOST_EFFECT_DATABASE_WRITE)
#define E_NET (REAPER_HOST_EFFECT_NETWORK_CONNECT | REAPER_HOST_EFFECT_NETWORK_SEND | REAPER_HOST_EFFECT_NETWORK_RECEIVE)

static const ReaperHostOperationInfo HOST_OPERATIONS[] = {
    { "fs.open.read", REAPER_PLATFORM_OP_FILE_OPEN_READ, E_FS_READ, REAPER_HOST_CAP_FILESYSTEM_READ | REAPER_HOST_CAP_FILESYSTEM_ROOTED | REAPER_HOST_CAP_RESOURCE_ACQUIRE, REAPER_HOST_ADAPTER_FILESYSTEM, HOSTED_PROFILES, 30000U },
    { "fs.open.atomic_write", REAPER_PLATFORM_OP_FILE_OPEN_WRITE, E_FS_WRITE, REAPER_HOST_CAP_FILESYSTEM_WRITE | REAPER_HOST_CAP_FILESYSTEM_ROOTED | REAPER_HOST_CAP_RESOURCE_ACQUIRE, REAPER_HOST_ADAPTER_FILESYSTEM, HOSTED_PROFILES, 30000U },
    { "fs.read.block", REAPER_PLATFORM_OP_FILE_READ, E_FS_READ_BLOCK, REAPER_HOST_CAP_FILESYSTEM_READ | REAPER_HOST_CAP_FILESYSTEM_ROOTED | REAPER_HOST_CAP_RESOURCE_BORROW, REAPER_HOST_ADAPTER_FILESYSTEM, HOSTED_PROFILES, 30000U },
    { "fs.write.block", REAPER_PLATFORM_OP_FILE_WRITE, E_FS_WRITE_BLOCK, REAPER_HOST_CAP_FILESYSTEM_WRITE | REAPER_HOST_CAP_FILESYSTEM_ROOTED | REAPER_HOST_CAP_RESOURCE_BORROW, REAPER_HOST_ADAPTER_FILESYSTEM, HOSTED_PROFILES, 30000U },
    { "fs.stat", REAPER_PLATFORM_OP_FILE_STAT, REAPER_HOST_EFFECT_FILESYSTEM_METADATA, REAPER_HOST_CAP_FILESYSTEM_METADATA | REAPER_HOST_CAP_FILESYSTEM_ROOTED, REAPER_HOST_ADAPTER_FILESYSTEM, HOSTED_PROFILES, 30000U },
    { "fs.rename.atomic", REAPER_PLATFORM_OP_FILE_RENAME_ATOMIC, REAPER_HOST_EFFECT_FILESYSTEM_WRITE, REAPER_HOST_CAP_FILESYSTEM_WRITE | REAPER_HOST_CAP_FILESYSTEM_RENAME | REAPER_HOST_CAP_FILESYSTEM_ROOTED, REAPER_HOST_ADAPTER_FILESYSTEM, HOSTED_PROFILES, 30000U },
    { "fs.close", REAPER_PLATFORM_OP_HANDLE_CLOSE, E_DB_RELEASE, REAPER_HOST_CAP_RESOURCE_RELEASE, REAPER_HOST_ADAPTER_FILESYSTEM, HOSTED_PROFILES, 30000U },

    { "db.open", REAPER_PLATFORM_OP_DATABASE_OPEN, E_DB_OPEN, REAPER_HOST_CAP_DATABASE_OPEN | REAPER_HOST_CAP_FILESYSTEM_ROOTED | REAPER_HOST_CAP_RESOURCE_ACQUIRE, REAPER_HOST_ADAPTER_SQLITE, HOSTED_PROFILES, 30000U },
    { "db.close", REAPER_PLATFORM_OP_DATABASE_CLOSE, E_DB_RELEASE, REAPER_HOST_CAP_RESOURCE_RELEASE, REAPER_HOST_ADAPTER_SQLITE, HOSTED_PROFILES, 30000U },
    { "db.prepare", REAPER_PLATFORM_OP_DATABASE_PREPARE, E_DB_QUERY, REAPER_HOST_CAP_DATABASE_QUERY, REAPER_HOST_ADAPTER_SQLITE, HOSTED_PROFILES, 30000U },
    { "db.bind", REAPER_PLATFORM_OP_DATABASE_BIND, E_DB_QUERY, REAPER_HOST_CAP_DATABASE_QUERY, REAPER_HOST_ADAPTER_SQLITE, HOSTED_PROFILES, 30000U },
    { "db.step", REAPER_PLATFORM_OP_DATABASE_STEP, E_DB_QUERY, REAPER_HOST_CAP_DATABASE_QUERY, REAPER_HOST_ADAPTER_SQLITE, HOSTED_PROFILES, 30000U },
    { "db.finalize", REAPER_PLATFORM_OP_DATABASE_FINALIZE, E_DB_RELEASE, REAPER_HOST_CAP_DATABASE_QUERY, REAPER_HOST_ADAPTER_SQLITE, HOSTED_PROFILES, 30000U },
    { "db.tx.begin", REAPER_PLATFORM_OP_DATABASE_TX_BEGIN, E_DB_TX, REAPER_HOST_CAP_DATABASE_TRANSACTION, REAPER_HOST_ADAPTER_SQLITE, HOSTED_PROFILES, 30000U },
    { "db.tx.commit", REAPER_PLATFORM_OP_DATABASE_TX_COMMIT, E_DB_TX, REAPER_HOST_CAP_DATABASE_TRANSACTION, REAPER_HOST_ADAPTER_SQLITE, HOSTED_PROFILES, 30000U },
    { "db.tx.rollback", REAPER_PLATFORM_OP_DATABASE_TX_ROLLBACK, E_DB_TX, REAPER_HOST_CAP_DATABASE_TRANSACTION, REAPER_HOST_ADAPTER_SQLITE, HOSTED_PROFILES, 30000U },

    { "net.https.request", REAPER_PLATFORM_OP_HTTPS_REQUEST, E_NET, REAPER_HOST_CAP_NETWORK_CONNECT | REAPER_HOST_CAP_NETWORK_SEND | REAPER_HOST_CAP_NETWORK_RECEIVE, REAPER_HOST_ADAPTER_HTTPS, HOSTED_PROFILES, 60000U },
    { "installer.release.list", REAPER_PLATFORM_OP_INSTALL_RELEASE_LIST, REAPER_HOST_EFFECT_NETWORK_CONNECT | REAPER_HOST_EFFECT_NETWORK_RECEIVE, REAPER_HOST_CAP_NETWORK_CONNECT | REAPER_HOST_CAP_NETWORK_RECEIVE, REAPER_HOST_ADAPTER_HTTPS, HOSTED_PROFILES, 60000U },
    { "installer.asset.download", REAPER_PLATFORM_OP_INSTALL_ASSET_DOWNLOAD, REAPER_HOST_EFFECT_NETWORK_CONNECT | REAPER_HOST_EFFECT_NETWORK_RECEIVE | REAPER_HOST_EFFECT_FILESYSTEM_WRITE, REAPER_HOST_CAP_NETWORK_CONNECT | REAPER_HOST_CAP_NETWORK_RECEIVE | REAPER_HOST_CAP_FILESYSTEM_STAGE | REAPER_HOST_CAP_FILESYSTEM_ROOTED, REAPER_HOST_ADAPTER_HTTPS, HOSTED_PROFILES, 60000U },
    { "installer.asset.verify", REAPER_PLATFORM_OP_INSTALL_VERIFY_DIGEST, REAPER_HOST_EFFECT_CRYPTO_HASH, REAPER_HOST_CAP_INSTALLER_VERIFY, REAPER_HOST_ADAPTER_CRYPTO, HOSTED_PROFILES, 30000U },
    { "installer.archive.extract.safe", REAPER_PLATFORM_OP_INSTALL_ARCHIVE_EXTRACT_SAFE, REAPER_HOST_EFFECT_FILESYSTEM_WRITE, REAPER_HOST_CAP_FILESYSTEM_STAGE | REAPER_HOST_CAP_FILESYSTEM_ROOTED, REAPER_HOST_ADAPTER_FILESYSTEM, HOSTED_PROFILES, 60000U },
    { "installer.publish.atomic", REAPER_PLATFORM_OP_INSTALL_PUBLISH_ATOMIC, REAPER_HOST_EFFECT_FILESYSTEM_WRITE | REAPER_HOST_EFFECT_FILESYSTEM_RENAME, REAPER_HOST_CAP_FILESYSTEM_INSTALL | REAPER_HOST_CAP_FILESYSTEM_ROOTED, REAPER_HOST_ADAPTER_FILESYSTEM, HOSTED_PROFILES, 30000U },
    { "installer.record", REAPER_PLATFORM_OP_INSTALL_RECORD, REAPER_HOST_EFFECT_FILESYSTEM_WRITE, REAPER_HOST_CAP_FILESYSTEM_INSTALL | REAPER_HOST_CAP_FILESYSTEM_ROOTED, REAPER_HOST_ADAPTER_FILESYSTEM, HOSTED_PROFILES, 30000U }
};

static const ReaperHostOperationInfo *find_operation(
    const char *name, size_t name_bytes
) {
    size_t index;
    if (name == NULL || name_bytes == 0U ||
        name_bytes > REAPER_HOST_GATEWAY_OPERATION_MAX_BYTES) return NULL;
    for (index = 0U; index < sizeof HOST_OPERATIONS / sizeof HOST_OPERATIONS[0]; ++index) {
        size_t expected = strlen(HOST_OPERATIONS[index].name);
        if (expected == name_bytes &&
            memcmp(name, HOST_OPERATIONS[index].name, expected) == 0) {
            return &HOST_OPERATIONS[index];
        }
    }
    return NULL;
}

static ReaperHostGatewayStatus fail(
    ReaperHostGatewayResponseV1 *response, ReaperHostGatewayStatus status
) {
    response->status = status;
    response->platform_status = REAPER_PLATFORM_INVALID_ARGUMENT;
    response->value = 0U;
    response->handle = 0U;
    response->output_bytes = 0U;
    return status;
}

ReaperHostGatewayStatus reaper_host_gateway_call_v1(
    ReaperPlatformContext *platform,
    const ReaperHostGatewayGrantV1 *grant,
    const ReaperHostGatewayRequestV1 *request,
    ReaperHostGatewayResponseV1 *response
) {
    const ReaperHostOperationInfo *operation;
    ReaperPlatformRequest platform_request;
    ReaperPlatformResponse platform_response;
    ReaperPlatformStatus platform_status;

    if (response == NULL) return REAPER_HOST_GATEWAY_INVALID_ARGUMENT;
    response->abi_version = REAPER_HOST_GATEWAY_ABI_VERSION;
    response->struct_size = (uint32_t)sizeof(*response);
    response->status = REAPER_HOST_GATEWAY_INVALID_ARGUMENT;
    response->platform_status = REAPER_PLATFORM_INVALID_ARGUMENT;
    response->value = 0U;
    response->handle = 0U;
    response->output_bytes = 0U;

    if (platform == NULL || grant == NULL || request == NULL) {
        return fail(response, REAPER_HOST_GATEWAY_INVALID_ARGUMENT);
    }
    if (grant->abi_version != REAPER_HOST_GATEWAY_ABI_VERSION ||
        grant->struct_size < (uint32_t)sizeof(*grant) ||
        request->abi_version != REAPER_HOST_GATEWAY_ABI_VERSION ||
        request->struct_size < (uint32_t)sizeof(*request)) {
        return fail(response, REAPER_HOST_GATEWAY_ABI_MISMATCH);
    }
    if (grant->grant_id == 0U || grant->max_timeout_ms == 0U ||
        grant->max_payload_bytes == 0U ||
        grant->max_payload_bytes > REAPER_HOST_GATEWAY_PAYLOAD_MAX_BYTES ||
        request->request_id == 0U || request->runtime_profile == 0U ||
        (request->runtime_profile & (request->runtime_profile - 1U)) != 0U ||
        (request->payload_bytes > 0U && request->payload == NULL) ||
        (response->output_capacity > 0U && response->output == NULL)) {
        return fail(response, REAPER_HOST_GATEWAY_INVALID_ARGUMENT);
    }
    if (request->payload_bytes > grant->max_payload_bytes ||
        request->payload_bytes > REAPER_HOST_GATEWAY_PAYLOAD_MAX_BYTES ||
        response->output_capacity > grant->max_payload_bytes ||
        response->output_capacity > REAPER_HOST_GATEWAY_PAYLOAD_MAX_BYTES) {
        return fail(response, REAPER_HOST_GATEWAY_PAYLOAD_LIMIT);
    }

    operation = find_operation(request->operation, request->operation_bytes);
    if (operation == NULL) return fail(response, REAPER_HOST_GATEWAY_UNKNOWN_OPERATION);
    if (request->declared_effects != operation->effects ||
        (grant->effects & operation->effects) != operation->effects) {
        return fail(response, REAPER_HOST_GATEWAY_EFFECT_DENIED);
    }
    if ((grant->capabilities & operation->capabilities) != operation->capabilities) {
        return fail(response, REAPER_HOST_GATEWAY_CAPABILITY_DENIED);
    }
    if ((grant->adapters & operation->adapter) != operation->adapter) {
        return fail(response, REAPER_HOST_GATEWAY_ADAPTER_UNAVAILABLE);
    }
    if ((grant->allowed_profiles & request->runtime_profile) != request->runtime_profile ||
        (operation->profiles & request->runtime_profile) != request->runtime_profile) {
        return fail(response, REAPER_HOST_GATEWAY_PROFILE_DENIED);
    }
    if (request->timeout_ms == 0U ||
        request->timeout_ms > operation->maximum_timeout_ms ||
        request->timeout_ms > grant->max_timeout_ms) {
        return fail(response, REAPER_HOST_GATEWAY_TIMEOUT_DENIED);
    }

    memset(&platform_request, 0, sizeof(platform_request));
    platform_request.operation = operation->platform_operation;
    platform_request.flags = request->flags;
    platform_request.handle = request->platform_handle;
    platform_request.arg0 = request->arg0;
    platform_request.arg1 = request->arg1;
    platform_request.input = request->payload;
    platform_request.input_size = (uint32_t)request->payload_bytes;

    memset(&platform_response, 0, sizeof(platform_response));
    platform_response.output = response->output;
    platform_response.output_capacity = (uint32_t)response->output_capacity;

    platform_status = reaper_platform_call(platform, &platform_request, &platform_response);
    response->platform_status = platform_status;
    response->output_bytes = (size_t)platform_response.output_size;
    response->value = platform_response.value;
    response->handle = platform_response.handle;

    if (platform_status != REAPER_PLATFORM_OK) {
        response->status = REAPER_HOST_GATEWAY_PLATFORM_FAILURE;
        return response->status;
    }
    response->status = REAPER_HOST_GATEWAY_OK;
    return REAPER_HOST_GATEWAY_OK;
}

const char *reaper_host_gateway_status_name(ReaperHostGatewayStatus status) {
    static const char *const names[] = {
        "ok", "invalid-argument", "abi-mismatch", "unknown-operation",
        "effect-denied", "capability-denied", "adapter-unavailable", "profile-denied",
        "timeout-denied", "payload-limit", "platform-failure"
    };
    if ((unsigned int)status >= sizeof names / sizeof names[0]) return "unknown-status";
    return names[(unsigned int)status];
}
