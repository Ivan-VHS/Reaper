#ifndef REAPER_REPOSITORY_KERNEL_H
#define REAPER_REPOSITORY_KERNEL_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_REPOSITORY_KERNEL_ABI_VERSION UINT32_C(1)
#define REAPER_REPOSITORY_CONTRACT_VERSION UINT32_C(1)
#define REAPER_REPOSITORY_PROVIDER_MAX UINT32_C(13)
#define REAPER_REPOSITORY_OPERATION_MAX UINT32_C(64)
#define REAPER_REPOSITORY_OPERATION_ID_MAX_BYTES UINT32_C(63)
#define REAPER_REPOSITORY_PAYLOAD_MAX_BYTES UINT32_C(65536)

#define REAPER_REPOSITORY_EFFECT_STATE_READ       (UINT64_C(1) << 0)
#define REAPER_REPOSITORY_EFFECT_STATE_WRITE      (UINT64_C(1) << 1)
#define REAPER_REPOSITORY_EFFECT_PROCESS_EXECUTE  (UINT64_C(1) << 2)
#define REAPER_REPOSITORY_EFFECT_NETWORK          (UINT64_C(1) << 3)
#define REAPER_REPOSITORY_EFFECT_HARDWARE_READ    (UINT64_C(1) << 4)
#define REAPER_REPOSITORY_EFFECT_HARDWARE_WRITE   (UINT64_C(1) << 5)
#define REAPER_REPOSITORY_EFFECT_AUDIO_RENDER     (UINT64_C(1) << 6)
#define REAPER_REPOSITORY_EFFECT_MEDIA_RENDER     (UINT64_C(1) << 7)
#define REAPER_REPOSITORY_EFFECT_KERNEL_PRIVILEGE (UINT64_C(1) << 8)
#define REAPER_REPOSITORY_EFFECT_GIT_ACTUATION    (UINT64_C(1) << 9)
#define REAPER_REPOSITORY_EFFECT_BUILD            (UINT64_C(1) << 10)
#define REAPER_REPOSITORY_EFFECT_SIMULATION       (UINT64_C(1) << 11)
#define REAPER_REPOSITORY_EFFECT_RESEARCH_COMPUTE (UINT64_C(1) << 12)
#define REAPER_REPOSITORY_EFFECT_PUBLISH          (UINT64_C(1) << 13)
#define REAPER_REPOSITORY_EFFECT_KNOWN ((UINT64_C(1) << 14) - UINT64_C(1))

typedef enum ReaperRepositoryStatus {
    REAPER_REPOSITORY_OK = 0,
    REAPER_REPOSITORY_INVALID_ARGUMENT = 1,
    REAPER_REPOSITORY_ABI_MISMATCH = 2,
    REAPER_REPOSITORY_UNKNOWN_REPOSITORY = 3,
    REAPER_REPOSITORY_PROVIDER_UNAVAILABLE = 4,
    REAPER_REPOSITORY_DUPLICATE_PROVIDER = 5,
    REAPER_REPOSITORY_INVALID_PROVIDER = 6,
    REAPER_REPOSITORY_UNKNOWN_OPERATION = 7,
    REAPER_REPOSITORY_CONTRACT_MISMATCH = 8,
    REAPER_REPOSITORY_EFFECT_MISMATCH = 9,
    REAPER_REPOSITORY_EFFECT_DENIED = 10,
    REAPER_REPOSITORY_PAYLOAD_LIMIT = 11,
    REAPER_REPOSITORY_PROVIDER_FAILURE = 12,
    REAPER_REPOSITORY_RESPONSE_LIMIT = 13
} ReaperRepositoryStatus;

typedef struct ReaperRepositoryDescriptorV1 {
    const char *id;
    const char *full_name;
    const char *role;
    uint64_t allowed_effects;
} ReaperRepositoryDescriptorV1;

typedef struct ReaperRepositoryOperationV1 {
    const char *id;
    uint64_t required_effects;
    uint32_t max_payload_bytes;
} ReaperRepositoryOperationV1;

typedef struct ReaperRepositoryRequestV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t contract_version;
    const char *repository_id;
    const char *operation_id;
    uint64_t request_id;
    uint64_t declared_effects;
    uint64_t granted_effects;
    const void *payload;
    size_t payload_bytes;
} ReaperRepositoryRequestV1;

typedef struct ReaperRepositoryResponseV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    ReaperRepositoryStatus status;
    int32_t provider_status;
    uint64_t value;
    void *output;
    size_t output_capacity;
    size_t output_bytes;
} ReaperRepositoryResponseV1;

typedef int (*ReaperRepositoryInvokeV1)(
    void *context,
    const ReaperRepositoryRequestV1 *request,
    ReaperRepositoryResponseV1 *response
);

typedef struct ReaperRepositoryProviderV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t contract_version;
    const char *repository_id;
    const ReaperRepositoryOperationV1 *operations;
    size_t operation_count;
    ReaperRepositoryInvokeV1 invoke;
    void *context;
} ReaperRepositoryProviderV1;

/*
 * The kernel is initialized once, populated by trusted host adapters, then used
 * for dispatch. Register/unregister are startup/shutdown operations and must
 * not race with calls. Provider operation tables and contexts outlive dispatch.
 * A callback is a trusted native boundary, not a sandbox.
 */
typedef struct ReaperRepositoryKernelV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint32_t provider_count;
    ReaperRepositoryProviderV1 providers[REAPER_REPOSITORY_PROVIDER_MAX];
} ReaperRepositoryKernelV1;

void reaper_repository_kernel_init_v1(ReaperRepositoryKernelV1 *kernel);
size_t reaper_repository_count_v1(void);
const ReaperRepositoryDescriptorV1 *reaper_repository_at_v1(size_t index);
const ReaperRepositoryDescriptorV1 *reaper_repository_find_v1(const char *repository_id);

ReaperRepositoryStatus reaper_repository_provider_register_v1(
    ReaperRepositoryKernelV1 *kernel,
    const ReaperRepositoryProviderV1 *provider
);
ReaperRepositoryStatus reaper_repository_provider_unregister_v1(
    ReaperRepositoryKernelV1 *kernel,
    const char *repository_id
);
int reaper_repository_provider_available_v1(
    const ReaperRepositoryKernelV1 *kernel,
    const char *repository_id
);

/* The single native dispatch entry point used by Reaper host/runtime adapters. */
ReaperRepositoryStatus reaper_repository_call_v1(
    ReaperRepositoryKernelV1 *kernel,
    const ReaperRepositoryRequestV1 *request,
    ReaperRepositoryResponseV1 *response
);

const char *reaper_repository_status_name(ReaperRepositoryStatus status);

#ifdef __cplusplus
}
#endif

#endif /* REAPER_REPOSITORY_KERNEL_H */
