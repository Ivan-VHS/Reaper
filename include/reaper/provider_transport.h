#ifndef REAPER_PROVIDER_TRANSPORT_H
#define REAPER_PROVIDER_TRANSPORT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_PROVIDER_TRANSPORT_ABI_V1 UINT32_C(1)
#define REAPER_PROVIDER_MAX_PAYLOAD_BYTES UINT32_C(1048576)
#define REAPER_PROVIDER_MAX_TIMEOUT_MS UINT32_C(60000)
#define REAPER_PROVIDER_ID_CAPACITY 64U
#define REAPER_PROVIDER_OPERATION_CAPACITY 96U
#define REAPER_PROVIDER_CONTRACT_CAPACITY 96U
#define REAPER_PROVIDER_CONTRACT_VERSION_CAPACITY 16U
#define REAPER_PROVIDER_PRINCIPAL_CAPACITY 64U
#define REAPER_PROVIDER_CAPABILITY_CAPACITY 64U
#define REAPER_PROVIDER_ERROR_CAPACITY 64U
#define REAPER_PROVIDER_REVISION_CAPACITY 65U
#define REAPER_PROVIDER_REQUEST_HEADER_BYTES UINT32_C(452)
#define REAPER_PROVIDER_RESPONSE_HEADER_BYTES UINT32_C(168)

enum {
    REAPER_PROVIDER_PERMISSION_READ = UINT32_C(1) << 0,
    REAPER_PROVIDER_PERMISSION_WRITE = UINT32_C(1) << 1,
    REAPER_PROVIDER_PERMISSION_EXECUTE = UINT32_C(1) << 2,
    REAPER_PROVIDER_PERMISSION_DEVICE = UINT32_C(1) << 3,
    REAPER_PROVIDER_PERMISSION_NETWORK = UINT32_C(1) << 4
};

typedef enum {
    REAPER_PROVIDER_OK = 0,
    REAPER_PROVIDER_INVALID_ARGUMENT = 1,
    REAPER_PROVIDER_INVALID_VERSION = 2,
    REAPER_PROVIDER_INVALID_IDENTITY = 3,
    REAPER_PROVIDER_INVALID_REQUEST = 4,
    REAPER_PROVIDER_PERMISSION_DENIED = 5,
    REAPER_PROVIDER_RESOURCE_LIMIT = 6,
    REAPER_PROVIDER_TIMEOUT = 7,
    REAPER_PROVIDER_TRANSPORT_FAILURE = 8,
    REAPER_PROVIDER_REMOTE_FAILURE = 9,
    REAPER_PROVIDER_PROTOCOL_FAILURE = 10
} ReaperProviderStatus;

typedef struct {
    uint32_t max_request_bytes;
    uint32_t max_response_bytes;
    uint64_t max_work_units;
    uint64_t max_memory_bytes;
    uint32_t max_open_handles;
    uint32_t timeout_ms;
} ReaperProviderBudgetV1;

typedef struct {
    uint32_t struct_size;
    uint32_t protocol_version;
    uint64_t request_id;
    char provider_id[REAPER_PROVIDER_ID_CAPACITY];
    char operation_id[REAPER_PROVIDER_OPERATION_CAPACITY];
    char contract_id[REAPER_PROVIDER_CONTRACT_CAPACITY];
    char contract_version[REAPER_PROVIDER_CONTRACT_VERSION_CAPACITY];
    char principal_id[REAPER_PROVIDER_PRINCIPAL_CAPACITY];
    char capability_id[REAPER_PROVIDER_CAPABILITY_CAPACITY];
    uint32_t required_permissions;
    const uint8_t *payload;
    uint32_t payload_size;
    ReaperProviderBudgetV1 budget;
} ReaperProviderRequestV1;

typedef struct {
    uint32_t struct_size;
    uint32_t protocol_version;
    uint64_t request_id;
    ReaperProviderStatus status;
    uint8_t *payload;
    uint32_t payload_capacity;
    uint32_t payload_size;
    uint64_t work_units;
    uint64_t peak_memory_bytes;
    uint32_t peak_open_handles;
    char provider_revision[REAPER_PROVIDER_REVISION_CAPACITY];
    char error_code[REAPER_PROVIDER_ERROR_CAPACITY];
} ReaperProviderResultV1;

typedef ReaperProviderStatus (*ReaperProviderAuthorizeV1)(
    const ReaperProviderRequestV1 *request, void *host_context);
typedef uint64_t (*ReaperProviderMonotonicNowV1)(void *host_context);

/* The trusted host owns local IPC (named pipe, Unix socket or another
 * explicitly configured channel). It must enforce deadline_ns, cancellation
 * and cleanup. A late result is TIMEOUT: its side effects are not assumed. */
typedef ReaperProviderStatus (*ReaperProviderExchangeV1)(
    const uint8_t *request_frame, uint32_t request_frame_size,
    uint8_t *response_frame, uint32_t response_frame_capacity,
    uint32_t *response_frame_size, uint64_t deadline_ns,
    void *host_context);

#if !defined(_WIN32)
/* A connected, host-authenticated AF_UNIX stream. The host creates/connects
 * the socket and verifies peer credentials before exposing this descriptor. */
typedef struct {
    int socket_fd;
} ReaperProviderPosixStreamV1;

uint64_t reaper_provider_posix_monotonic_now_ns(void *host_context);
ReaperProviderStatus reaper_provider_posix_stream_exchange_v1(
    const uint8_t *request_frame, uint32_t request_frame_size,
    uint8_t *response_frame, uint32_t response_frame_capacity,
    uint32_t *response_frame_size, uint64_t deadline_ns,
    void *host_context);
#endif

typedef struct {
    uint32_t struct_size;
    ReaperProviderAuthorizeV1 authorize;
    ReaperProviderMonotonicNowV1 monotonic_now_ns;
    ReaperProviderExchangeV1 exchange;
    void *host_context;
} ReaperProviderHostV1;

/* Pure validation: no permission grant or provider execution occurs here. */
ReaperProviderStatus reaper_provider_request_validate_v1(
    const ReaperProviderRequestV1 *request);

/* Caller supplies both scratch buffers; no allocation is performed.
 * A successful result is not by itself a provider-qualification decision. */
ReaperProviderStatus reaper_provider_transport_call_v1(
    const ReaperProviderRequestV1 *request,
    ReaperProviderResultV1 *result,
    const ReaperProviderHostV1 *host,
    uint8_t *request_frame, uint32_t request_frame_capacity,
    uint8_t *response_frame, uint32_t response_frame_capacity);

const char *reaper_provider_status_name(ReaperProviderStatus status);

#ifdef __cplusplus
}
#endif
#endif
