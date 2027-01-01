#ifndef REAPER_POLYGLOT_H
#define REAPER_POLYGLOT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_POLYGLOT_ABI_VERSION UINT32_C(1)
#define REAPER_POLYGLOT_MAX_ADAPTERS 256U
#define REAPER_POLYGLOT_MAX_ID_BYTES 63U
#define REAPER_POLYGLOT_MAX_VERSION_BYTES 31U
#define REAPER_POLYGLOT_MAX_PAYLOAD_BYTES (1024U * 1024U)
#define REAPER_POLYGLOT_MAX_TOKEN_BYTES 4096U
#define REAPER_POLYGLOT_MAX_JSON_DEPTH 64U
#define REAPER_POLYGLOT_DIAGNOSTIC_BYTES 256U

#define REAPER_POLYGLOT_CAP_INSPECT  (UINT64_C(1) << 0)
#define REAPER_POLYGLOT_CAP_VALIDATE (UINT64_C(1) << 1)
#define REAPER_POLYGLOT_CAP_COMPILE  (UINT64_C(1) << 2)
#define REAPER_POLYGLOT_CAP_EXECUTE  (UINT64_C(1) << 3)
#define REAPER_POLYGLOT_CAP_CALL     (UINT64_C(1) << 4)
#define REAPER_POLYGLOT_CAP_ALL \
    (REAPER_POLYGLOT_CAP_INSPECT | REAPER_POLYGLOT_CAP_VALIDATE | \
     REAPER_POLYGLOT_CAP_COMPILE | REAPER_POLYGLOT_CAP_EXECUTE | \
     REAPER_POLYGLOT_CAP_CALL)

/* Stable status values for the public C17 adapter ABI. */
typedef enum {
    REAPER_POLYGLOT_OK = 0,
    REAPER_POLYGLOT_INVALID_ARGUMENT = 1,
    REAPER_POLYGLOT_ABI_MISMATCH = 2,
    REAPER_POLYGLOT_LIMIT = 3,
    REAPER_POLYGLOT_DUPLICATE = 4,
    REAPER_POLYGLOT_REGISTRY_SEALED = 5,
    REAPER_POLYGLOT_REGISTRY_NOT_SEALED = 6,
    REAPER_POLYGLOT_NOT_FOUND = 7,
    REAPER_POLYGLOT_UNSUPPORTED = 8,
    REAPER_POLYGLOT_ACCESS_DENIED = 9,
    REAPER_POLYGLOT_ADAPTER_FAILURE = 10,
    REAPER_POLYGLOT_CONTRACT_VIOLATION = 11,
    REAPER_POLYGLOT_INVALID_JSON = 12
} ReaperPolyglotStatus;

typedef enum {
    REAPER_POLYGLOT_OPERATION_INSPECT = 1,
    REAPER_POLYGLOT_OPERATION_VALIDATE = 2,
    REAPER_POLYGLOT_OPERATION_COMPILE = 3,
    REAPER_POLYGLOT_OPERATION_EXECUTE = 4,
    REAPER_POLYGLOT_OPERATION_CALL = 5
} ReaperPolyglotOperation;

/* Additive ABI: keeps the existing adapter/request ABI v1 layouts unchanged. */
#define REAPER_POLYGLOT_SUBORDINATION_ABI_VERSION UINT32_C(1)

typedef enum {
    REAPER_POLYGLOT_AUTHORITY_CORE = 0,
    REAPER_POLYGLOT_AUTHORITY_SUBORDINATE = 1,
    REAPER_POLYGLOT_AUTHORITY_ADAPTER = 2,
    REAPER_POLYGLOT_AUTHORITY_SANDBOX = 3
} ReaperPolyglotAuthorityLevel;

typedef enum {
    REAPER_POLYGLOT_TRANSPORT_SYNC_C_ABI = 1,
    REAPER_POLYGLOT_TRANSPORT_ASYNC_IPC = 2,
    REAPER_POLYGLOT_TRANSPORT_ZERO_COPY_SHM = 3,
    REAPER_POLYGLOT_TRANSPORT_PARALLEL_STREAM = 4
} ReaperPolyglotTransportMode;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    ReaperPolyglotAuthorityLevel authority;
    ReaperPolyglotTransportMode transport;
} ReaperPolyglotRouteV1;

typedef enum {
    REAPER_POLYGLOT_ADAPTER_INSPECT_ONLY = 0,
    REAPER_POLYGLOT_ADAPTER_VERIFIED = 1
} ReaperPolyglotVerification;

typedef struct ReaperPolyglotAdapterV1 ReaperPolyglotAdapterV1;
typedef struct ReaperPolyglotRequestV1 ReaperPolyglotRequestV1;

typedef int (*ReaperPolyglotDispatchV1)(
    void *context,
    const ReaperPolyglotRequestV1 *request,
    char *response_json,
    size_t response_capacity,
    size_t *response_size,
    char *diagnostic,
    size_t diagnostic_capacity
);

typedef int (*ReaperPolyglotAuthorizeV1)(
    void *context,
    const ReaperPolyglotAdapterV1 *adapter,
    const ReaperPolyglotRequestV1 *request,
    const char *capability_token,
    size_t capability_token_size
);

struct ReaperPolyglotAdapterV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    char language_id[REAPER_POLYGLOT_MAX_ID_BYTES + 1U];
    char runtime_id[REAPER_POLYGLOT_MAX_ID_BYTES + 1U];
    char runtime_version[REAPER_POLYGLOT_MAX_VERSION_BYTES + 1U];
    uint64_t capabilities;
    ReaperPolyglotVerification verification;
    ReaperPolyglotDispatchV1 dispatch;
    void *context;
};

/* Requests carry an operation-specific JSON object. CALL requests use the
 * vhs.module-call.v1 envelope; the host validates that schema before dispatch. */
struct ReaperPolyglotRequestV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    ReaperPolyglotOperation operation;
    const char *request_json;
    uint64_t request_json_size;
    uint64_t memory_budget_bytes;
    uint64_t step_budget;
    uint64_t wall_time_ms;
    const char *capability_token;
    uint64_t capability_token_size;
};

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t allowed_capabilities;
    uint64_t max_request_bytes;
    uint64_t max_response_bytes;
    uint64_t max_memory_bytes;
    uint64_t max_steps;
    uint64_t max_wall_time_ms;
    ReaperPolyglotAuthorizeV1 authorize;
    void *authorization_context;
} ReaperPolyglotPolicyV1;

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    ReaperPolyglotAdapterV1 *adapters;
    size_t capacity;
    size_t count;
    uint64_t allowed_capabilities;
    uint64_t max_request_bytes;
    uint64_t max_response_bytes;
    uint64_t max_memory_bytes;
    uint64_t max_steps;
    uint64_t max_wall_time_ms;
    ReaperPolyglotAuthorizeV1 authorize;
    void *authorization_context;
    uint32_t sealed;
} ReaperPolyglotRegistryV1;

/* Caller owns storage and controls publication. Initialization/registration
 * are single-threaded; after seal, the registry is read-only and may be shared
 * using the host's normal synchronization. No heap allocation is performed. */
ReaperPolyglotStatus reaper_polyglot_registry_init(
    ReaperPolyglotRegistryV1 *registry,
    ReaperPolyglotAdapterV1 *adapter_storage,
    size_t adapter_capacity,
    const ReaperPolyglotPolicyV1 *policy,
    char *diagnostic,
    size_t diagnostic_capacity
);

ReaperPolyglotStatus reaper_polyglot_register_adapter(
    ReaperPolyglotRegistryV1 *registry,
    const ReaperPolyglotAdapterV1 *adapter,
    char *diagnostic,
    size_t diagnostic_capacity
);

ReaperPolyglotStatus reaper_polyglot_registry_seal(
    ReaperPolyglotRegistryV1 *registry,
    char *diagnostic,
    size_t diagnostic_capacity
);

size_t reaper_polyglot_adapter_count(const ReaperPolyglotRegistryV1 *registry);
const ReaperPolyglotAdapterV1 *reaper_polyglot_adapter_at(
    const ReaperPolyglotRegistryV1 *registry,
    size_t index
);

/* Language and runtime IDs are exact. A runtime must be selected explicitly;
 * the bridge never guesses between multiple runtimes for the same language. */
ReaperPolyglotStatus reaper_polyglot_dispatch(
    const ReaperPolyglotRegistryV1 *registry,
    const char *language_id,
    const char *runtime_id,
    const ReaperPolyglotRequestV1 *request,
    char *response_json,
    size_t response_capacity,
    size_t *response_size,
    char *diagnostic,
    size_t diagnostic_capacity
);

/* Preflight the L0-L3 authority/transport route; host tokens are checked at dispatch. */
ReaperPolyglotStatus reaper_polyglot_route_validate(
    const ReaperPolyglotRegistryV1 *registry,
    const char *language_id,
    const char *runtime_id,
    const ReaperPolyglotRouteV1 *route,
    ReaperPolyglotOperation operation,
    char *diagnostic,
    size_t diagnostic_capacity
);

ReaperPolyglotStatus reaper_polyglot_dispatch_routed(
    const ReaperPolyglotRegistryV1 *registry,
    const char *language_id,
    const char *runtime_id,
    const ReaperPolyglotRouteV1 *route,
    const ReaperPolyglotRequestV1 *request,
    char *response_json,
    size_t response_capacity,
    size_t *response_size,
    char *diagnostic,
    size_t diagnostic_capacity
);

const char *reaper_polyglot_authority_name(ReaperPolyglotAuthorityLevel authority);
const char *reaper_polyglot_transport_name(ReaperPolyglotTransportMode transport);
const char *reaper_polyglot_status_name(ReaperPolyglotStatus status);
const char *reaper_polyglot_operation_name(ReaperPolyglotOperation operation);

#ifdef __cplusplus
}
#endif

#endif
