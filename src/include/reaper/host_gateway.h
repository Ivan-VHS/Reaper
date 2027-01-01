#ifndef REAPER_HOST_GATEWAY_H
#define REAPER_HOST_GATEWAY_H

#include "reaper/platform_runtime.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_HOST_GATEWAY_ABI_VERSION UINT32_C(1)
#define REAPER_HOST_GATEWAY_OPERATION_MAX_BYTES 63U
#define REAPER_HOST_GATEWAY_PAYLOAD_MAX_BYTES REAPER_PLATFORM_MAX_PAYLOAD

#define REAPER_HOST_EFFECT_FILESYSTEM_READ      (UINT64_C(1) << 0)
#define REAPER_HOST_EFFECT_FILESYSTEM_WRITE     (UINT64_C(1) << 1)
#define REAPER_HOST_EFFECT_FILESYSTEM_METADATA  (UINT64_C(1) << 2)
#define REAPER_HOST_EFFECT_FILESYSTEM_RENAME    (UINT64_C(1) << 3)
#define REAPER_HOST_EFFECT_FILESYSTEM_STAGE     (UINT64_C(1) << 4)
#define REAPER_HOST_EFFECT_FILESYSTEM_INSTALL   (UINT64_C(1) << 5)
#define REAPER_HOST_EFFECT_RESOURCE_ACQUIRE     (UINT64_C(1) << 6)
#define REAPER_HOST_EFFECT_RESOURCE_BORROW      (UINT64_C(1) << 7)
#define REAPER_HOST_EFFECT_RESOURCE_RELEASE     (UINT64_C(1) << 8)
#define REAPER_HOST_EFFECT_BLOCKING_IO          (UINT64_C(1) << 9)
#define REAPER_HOST_EFFECT_DATABASE_READ        (UINT64_C(1) << 10)
#define REAPER_HOST_EFFECT_DATABASE_QUERY       (UINT64_C(1) << 11)
#define REAPER_HOST_EFFECT_DATABASE_OPEN        (UINT64_C(1) << 12)
#define REAPER_HOST_EFFECT_DATABASE_WRITE       (UINT64_C(1) << 13)
#define REAPER_HOST_EFFECT_DATABASE_TRANSACTION (UINT64_C(1) << 14)
#define REAPER_HOST_EFFECT_NETWORK_CONNECT      (UINT64_C(1) << 15)
#define REAPER_HOST_EFFECT_NETWORK_SEND         (UINT64_C(1) << 16)
#define REAPER_HOST_EFFECT_NETWORK_RECEIVE      (UINT64_C(1) << 17)
#define REAPER_HOST_EFFECT_CRYPTO_HASH          (UINT64_C(1) << 18)

#define REAPER_HOST_CAP_FILESYSTEM_READ     (UINT64_C(1) << 0)
#define REAPER_HOST_CAP_FILESYSTEM_WRITE    (UINT64_C(1) << 1)
#define REAPER_HOST_CAP_FILESYSTEM_METADATA (UINT64_C(1) << 2)
#define REAPER_HOST_CAP_FILESYSTEM_RENAME   (UINT64_C(1) << 3)
#define REAPER_HOST_CAP_FILESYSTEM_ROOTED   (UINT64_C(1) << 4)
#define REAPER_HOST_CAP_FILESYSTEM_STAGE    (UINT64_C(1) << 5)
#define REAPER_HOST_CAP_FILESYSTEM_INSTALL  (UINT64_C(1) << 6)
#define REAPER_HOST_CAP_RESOURCE_ACQUIRE    (UINT64_C(1) << 7)
#define REAPER_HOST_CAP_RESOURCE_BORROW     (UINT64_C(1) << 8)
#define REAPER_HOST_CAP_RESOURCE_RELEASE    (UINT64_C(1) << 9)
#define REAPER_HOST_CAP_DATABASE_OPEN       (UINT64_C(1) << 10)
#define REAPER_HOST_CAP_DATABASE_QUERY      (UINT64_C(1) << 11)
#define REAPER_HOST_CAP_DATABASE_TRANSACTION (UINT64_C(1) << 12)
#define REAPER_HOST_CAP_NETWORK_CONNECT     (UINT64_C(1) << 13)
#define REAPER_HOST_CAP_NETWORK_SEND        (UINT64_C(1) << 14)
#define REAPER_HOST_CAP_NETWORK_RECEIVE     (UINT64_C(1) << 15)
#define REAPER_HOST_CAP_INSTALLER_VERIFY    (UINT64_C(1) << 16)

#define REAPER_HOST_ADAPTER_FILESYSTEM (UINT32_C(1) << 0)
#define REAPER_HOST_ADAPTER_SQLITE     (UINT32_C(1) << 1)
#define REAPER_HOST_ADAPTER_HTTPS      (UINT32_C(1) << 2)
#define REAPER_HOST_ADAPTER_CRYPTO     (UINT32_C(1) << 3)

#define REAPER_HOST_PROFILE_HOSTED    (UINT32_C(1) << 0)
#define REAPER_HOST_PROFILE_SIMULATOR (UINT32_C(1) << 1)
#define REAPER_HOST_PROFILE_KERNEL    (UINT32_C(1) << 2)
#define REAPER_HOST_PROFILE_BOOT      (UINT32_C(1) << 3)

typedef enum ReaperHostGatewayStatus {
    REAPER_HOST_GATEWAY_OK = 0,
    REAPER_HOST_GATEWAY_INVALID_ARGUMENT = 1,
    REAPER_HOST_GATEWAY_ABI_MISMATCH = 2,
    REAPER_HOST_GATEWAY_UNKNOWN_OPERATION = 3,
    REAPER_HOST_GATEWAY_EFFECT_DENIED = 4,
    REAPER_HOST_GATEWAY_CAPABILITY_DENIED = 5,
    REAPER_HOST_GATEWAY_ADAPTER_UNAVAILABLE = 6,
    REAPER_HOST_GATEWAY_PROFILE_DENIED = 7,
    REAPER_HOST_GATEWAY_TIMEOUT_DENIED = 8,
    REAPER_HOST_GATEWAY_PAYLOAD_LIMIT = 9,
    REAPER_HOST_GATEWAY_PLATFORM_FAILURE = 10
} ReaperHostGatewayStatus;

typedef struct ReaperHostGatewayGrantV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t grant_id;
    uint64_t effects;
    uint64_t capabilities;
    uint32_t adapters;
    uint32_t allowed_profiles;
    uint32_t max_timeout_ms;
    uint32_t max_payload_bytes;
} ReaperHostGatewayGrantV1;

typedef struct ReaperHostGatewayRequestV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    const char *operation;
    size_t operation_bytes;
    uint64_t request_id;
    uint32_t runtime_profile;
    uint32_t timeout_ms;
    uint64_t declared_effects;
    uint64_t platform_handle;
    uint64_t arg0;
    uint64_t arg1;
    const void *payload;
    size_t payload_bytes;
    uint32_t flags;
    uint32_t reserved;
} ReaperHostGatewayRequestV1;

typedef struct ReaperHostGatewayResponseV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    ReaperHostGatewayStatus status;
    ReaperPlatformStatus platform_status;
    uint64_t value;
    uint64_t handle;
    void *output;
    size_t output_capacity;
    size_t output_bytes;
} ReaperHostGatewayResponseV1;

/* C is the narrow transport bridge; policy and operation selection stay in Reaper. */
ReaperHostGatewayStatus reaper_host_gateway_call_v1(
    ReaperPlatformContext *platform,
    const ReaperHostGatewayGrantV1 *grant,
    const ReaperHostGatewayRequestV1 *request,
    ReaperHostGatewayResponseV1 *response
);

const char *reaper_host_gateway_status_name(ReaperHostGatewayStatus status);

#ifdef __cplusplus
}
#endif

#endif
