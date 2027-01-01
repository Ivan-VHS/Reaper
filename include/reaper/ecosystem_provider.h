#ifndef REAPER_ECOSYSTEM_PROVIDER_H
#define REAPER_ECOSYSTEM_PROVIDER_H

/*
 * Reaper Portfolio Provider ABI v1.
 *
 * This is the single native entry point for first-party portfolio providers.
 * Registration is explicit and should complete before worker threads start.
 * Calls may then run concurrently only when the provider itself is thread-safe.
 * Native providers execute in-process; this ABI is not a security sandbox.
 */

#include <stddef.h>
#include <stdint.h>
#include "reaper/host_gateway.h"

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION UINT32_C(1)
#define REAPER_ECOSYSTEM_MAX_PROVIDERS 16U
#define REAPER_ECOSYSTEM_REPO_ID_CAPACITY 32U
#define REAPER_ECOSYSTEM_MAX_MESSAGE_BYTES (1024U * 1024U)

#define REAPER_ECOSYSTEM_CAP_PYTYLIKI_PROFILE  (UINT64_C(1) << 0)
#define REAPER_ECOSYSTEM_CAP_OPLAGUE_INSPECT   (UINT64_C(1) << 1)
#define REAPER_ECOSYSTEM_CAP_VENTUSAMPLE_AUDIO (UINT64_C(1) << 2)
#define REAPER_ECOSYSTEM_CAP_DAK_SYSTEM        (UINT64_C(1) << 3)
#define REAPER_ECOSYSTEM_CAP_KASKAD_RESEARCH   (UINT64_C(1) << 4)
#define REAPER_ECOSYSTEM_CAP_SAM_DELIVERY      (UINT64_C(1) << 5)
#define REAPER_ECOSYSTEM_CAP_KUNGEN_KNOWLEDGE  (UINT64_C(1) << 6)
#define REAPER_ECOSYSTEM_CAP_POTREBY_GAME      (UINT64_C(1) << 7)
#define REAPER_ECOSYSTEM_CAP_DIND_PRODUCTION   (UINT64_C(1) << 8)
#define REAPER_ECOSYSTEM_CAP_NOI_MEDIA         (UINT64_C(1) << 9)
#define REAPER_ECOSYSTEM_CAP_BUILDER_BUILD     (UINT64_C(1) << 10)
#define REAPER_ECOSYSTEM_CAP_HOPE_YOU_RISE     (UINT64_C(1) << 11)
#define REAPER_ECOSYSTEM_CAP_ALL               ((UINT64_C(1) << 12) - UINT64_C(1))

/* Effects are never implied by registration; each call needs an explicit grant. */
#define REAPER_ECOSYSTEM_EFFECT_FILESYSTEM_READ  (UINT64_C(1) << 0)
#define REAPER_ECOSYSTEM_EFFECT_FILESYSTEM_WRITE (UINT64_C(1) << 1)
#define REAPER_ECOSYSTEM_EFFECT_PROCESS          (UINT64_C(1) << 2)
#define REAPER_ECOSYSTEM_EFFECT_NETWORK          (UINT64_C(1) << 3)
#define REAPER_ECOSYSTEM_EFFECT_DEVICE           (UINT64_C(1) << 4)
#define REAPER_ECOSYSTEM_EFFECT_REALTIME          (UINT64_C(1) << 5)
#define REAPER_ECOSYSTEM_EFFECT_ALL               ((UINT64_C(1) << 6) - UINT64_C(1))

typedef enum ReaperEcosystemStatus {
    REAPER_ECOSYSTEM_OK = 0,
    REAPER_ECOSYSTEM_INVALID_ARGUMENT = -1,
    REAPER_ECOSYSTEM_ABI_MISMATCH = -2,
    REAPER_ECOSYSTEM_UNKNOWN_REPOSITORY = -3,
    REAPER_ECOSYSTEM_DUPLICATE_PROVIDER = -4,
    REAPER_ECOSYSTEM_REGISTRY_FULL = -5,
    REAPER_ECOSYSTEM_CAPABILITY_DENIED = -6,
    REAPER_ECOSYSTEM_EFFECT_DENIED = -7,
    REAPER_ECOSYSTEM_PROVIDER_UNAVAILABLE = -8,
    REAPER_ECOSYSTEM_PAYLOAD_LIMIT = -9,
    REAPER_ECOSYSTEM_PROVIDER_FAILURE = -10,
    REAPER_ECOSYSTEM_PROVIDER_RESPONSE_INVALID = -11,
    REAPER_ECOSYSTEM_AMBIGUOUS_CAPABILITY = -12
} ReaperEcosystemStatus;

typedef struct ReaperEcosystemRequestV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t request_id;
    uint64_t capability;
    uint64_t required_effects;
    const void *input;
    size_t input_bytes;
} ReaperEcosystemRequestV1;

typedef struct ReaperEcosystemResponseV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    ReaperEcosystemStatus status;
    int32_t provider_status;
    void *output;
    size_t output_capacity;
    size_t output_bytes;
} ReaperEcosystemResponseV1;

typedef int32_t (*ReaperEcosystemInvokeFn)(
    void *provider_context,
    const ReaperEcosystemRequestV1 *request,
    ReaperEcosystemResponseV1 *response
);

typedef struct ReaperEcosystemProviderDescriptorV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    const char *repository_id;
    uint64_t capabilities;
    uint64_t allowed_effects;
    size_t max_request_bytes;
    size_t max_response_bytes;
    ReaperEcosystemInvokeFn invoke;
    void *provider_context;
} ReaperEcosystemProviderDescriptorV1;

typedef struct ReaperEcosystemProviderSlotV1 {
    char repository_id[REAPER_ECOSYSTEM_REPO_ID_CAPACITY];
    uint64_t capabilities;
    uint64_t allowed_effects;
    size_t max_request_bytes;
    size_t max_response_bytes;
    ReaperEcosystemInvokeFn invoke;
    void *provider_context;
} ReaperEcosystemProviderSlotV1;

typedef struct ReaperEcosystemRegistryV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    size_t provider_count;
    ReaperEcosystemProviderSlotV1 providers[REAPER_ECOSYSTEM_MAX_PROVIDERS];
} ReaperEcosystemRegistryV1;

typedef struct ReaperEcosystemPeerInfoV1 {
    const char *repository_id;
    const char *repository_full_name;
    const char *domain;
    uint64_t primary_capability;
} ReaperEcosystemPeerInfoV1;

/* Static portfolio inventory: Reaper plus the twelve first-party providers. */
size_t rpr_ecosystem_peer_count(void);
const ReaperEcosystemPeerInfoV1 *rpr_ecosystem_peer_at(size_t index);
const ReaperEcosystemPeerInfoV1 *rpr_ecosystem_peer_find(const char *repository_id);

void rpr_ecosystem_registry_init(ReaperEcosystemRegistryV1 *registry);
size_t rpr_ecosystem_registered_provider_count(
    const ReaperEcosystemRegistryV1 *registry
);
int rpr_ecosystem_provider_is_registered(
    const ReaperEcosystemRegistryV1 *registry,
    const char *repository_id
);

ReaperEcosystemStatus rpr_ecosystem_provider_register(
    ReaperEcosystemRegistryV1 *registry,
    const ReaperEcosystemProviderDescriptorV1 *descriptor
);

/* The canonical dispatch entry point. Grants are per-call and default to zero. */
ReaperEcosystemStatus rpr_ecosystem_invoke(
    const ReaperEcosystemRegistryV1 *registry,
    const char *repository_id,
    const ReaperEcosystemRequestV1 *request,
    uint64_t invocation_effect_grants,
    ReaperEcosystemResponseV1 *response
);

/* Capability routing resolves the owning repository and uses the same dispatcher. */
ReaperEcosystemStatus rpr_ecosystem_invoke_capability(
    const ReaperEcosystemRegistryV1 *registry,
    const ReaperEcosystemRequestV1 *request,
    uint64_t invocation_effect_grants,
    ReaperEcosystemResponseV1 *response
);

/* Map an existing Reaper host grant into per-call provider effects. The current
 * host gateway authorizes filesystem and HTTPS effects only; process, device and
 * real-time requests remain denied until their host policies exist. */
ReaperEcosystemStatus rpr_ecosystem_invoke_with_host_grant_v1(
    const ReaperEcosystemRegistryV1 *registry,
    const char *repository_id,
    const ReaperEcosystemRequestV1 *request,
    const ReaperHostGatewayGrantV1 *host_grant,
    ReaperEcosystemResponseV1 *response
);

ReaperEcosystemStatus rpr_ecosystem_invoke_capability_with_host_grant_v1(
    const ReaperEcosystemRegistryV1 *registry,
    const ReaperEcosystemRequestV1 *request,
    const ReaperHostGatewayGrantV1 *host_grant,
    ReaperEcosystemResponseV1 *response
);

const char *rpr_ecosystem_status_name(ReaperEcosystemStatus status);

#ifdef __cplusplus
}
#endif

#endif /* REAPER_ECOSYSTEM_PROVIDER_H */
