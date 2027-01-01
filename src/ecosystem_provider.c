#include "reaper/ecosystem_provider.h"

#include <string.h>

static const ReaperEcosystemPeerInfoV1 kPeers[] = {
    { "pytyliki", "Ivan-VHS/Pytyliki", "processor-profiling-and-native-compute", REAPER_ECOSYSTEM_CAP_PYTYLIKI_PROFILE },
    { "oplague", "Ivan-VHS/OPlague", "read-only-device-and-package-inspection", REAPER_ECOSYSTEM_CAP_OPLAGUE_INSPECT },
    { "ventusample", "Ivan-VHS/VentuSample", "offline-audio-generation-and-dsp", REAPER_ECOSYSTEM_CAP_VENTUSAMPLE_AUDIO },
    { "dak", "Ivan-VHS/DAK", "operating-system-and-native-platform", REAPER_ECOSYSTEM_CAP_DAK_SYSTEM },
    { "kaskad", "Ivan-VHS/Kaskad", "mathematical-research-and-exact-computation", REAPER_ECOSYSTEM_CAP_KASKAD_RESEARCH },
    { "sam", "Ivan-VHS/SAM", "delivery-policy-and-merge-evidence", REAPER_ECOSYSTEM_CAP_SAM_DELIVERY },
    { "kungen", "Ivan-VHS/Kungen", "karate-curriculum-and-methodology-content", REAPER_ECOSYSTEM_CAP_KUNGEN_KNOWLEDGE },
    { "potreby", "Ivan-VHS/Potreby", "tactical-fighting-game-application", REAPER_ECOSYSTEM_CAP_POTREBY_GAME },
    { "dind", "Ivan-VHS/DIND", "video-animation-and-production-planning", REAPER_ECOSYSTEM_CAP_DIND_PRODUCTION },
    { "noi", "Ivan-VHS/Noi", "offline-media-and-look-development", REAPER_ECOSYSTEM_CAP_NOI_MEDIA },
    { "builder-upt", "Ivan-VHS/Builder-UPT", "build-toolchain-and-release-orchestration", REAPER_ECOSYSTEM_CAP_BUILDER_BUILD },
    { "hope-you-rise", "Ivan-VHS/HopeYouRise", "reusable-deterministic-game-engine", REAPER_ECOSYSTEM_CAP_HOPE_YOU_RISE }
};

static const size_t kPeerCount = sizeof(kPeers) / sizeof(kPeers[0]);

static int valid_repository_id(const char *repository_id) {
    size_t index;
    size_t length = 0U;

    if (repository_id == NULL || repository_id[0] == '\0') return 0;
    while (repository_id[length] != '\0') {
        const unsigned char value = (unsigned char)repository_id[length];
        if (length >= REAPER_ECOSYSTEM_REPO_ID_CAPACITY - 1U) return 0;
        if (!((value >= (unsigned char)'a' && value <= (unsigned char)'z') ||
              (value >= (unsigned char)'0' && value <= (unsigned char)'9') ||
              value == (unsigned char)'-')) return 0;
        length++;
    }
    if (length == 0U) return 0;
    for (index = 0U; index < length; ++index) {
        if (repository_id[index] == '/' || repository_id[index] == '\\') return 0;
    }
    return 1;
}

static const ReaperEcosystemProviderSlotV1 *find_provider(
    const ReaperEcosystemRegistryV1 *registry,
    const char *repository_id
) {
    size_t index;
    for (index = 0U; index < registry->provider_count; ++index) {
        if (strcmp(registry->providers[index].repository_id, repository_id) == 0) {
            return &registry->providers[index];
        }
    }
    return NULL;
}

static ReaperEcosystemProviderSlotV1 *find_provider_mutable(
    ReaperEcosystemRegistryV1 *registry,
    const char *repository_id
) {
    size_t index;
    for (index = 0U; index < registry->provider_count; ++index) {
        if (strcmp(registry->providers[index].repository_id, repository_id) == 0) {
            return &registry->providers[index];
        }
    }
    return NULL;
}

static int registry_valid(const ReaperEcosystemRegistryV1 *registry) {
    return registry != NULL &&
        registry->abi_version == REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION &&
        registry->struct_size >= (uint32_t)sizeof(*registry) &&
        registry->provider_count <= REAPER_ECOSYSTEM_MAX_PROVIDERS;
}

size_t rpr_ecosystem_peer_count(void) {
    return kPeerCount;
}

const ReaperEcosystemPeerInfoV1 *rpr_ecosystem_peer_at(size_t index) {
    if (index >= kPeerCount) return NULL;
    return &kPeers[index];
}

const ReaperEcosystemPeerInfoV1 *rpr_ecosystem_peer_find(const char *repository_id) {
    size_t index;
    if (!valid_repository_id(repository_id)) return NULL;
    for (index = 0U; index < kPeerCount; ++index) {
        if (strcmp(kPeers[index].repository_id, repository_id) == 0) {
            return &kPeers[index];
        }
    }
    return NULL;
}

void rpr_ecosystem_registry_init(ReaperEcosystemRegistryV1 *registry) {
    if (registry == NULL) return;
    memset(registry, 0, sizeof(*registry));
    registry->abi_version = REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION;
    registry->struct_size = (uint32_t)sizeof(*registry);
}

size_t rpr_ecosystem_registered_provider_count(
    const ReaperEcosystemRegistryV1 *registry
) {
    if (!registry_valid(registry)) return 0U;
    return registry->provider_count;
}

int rpr_ecosystem_provider_is_registered(
    const ReaperEcosystemRegistryV1 *registry,
    const char *repository_id
) {
    if (!registry_valid(registry) || !valid_repository_id(repository_id)) return 0;
    return find_provider(registry, repository_id) != NULL;
}

ReaperEcosystemStatus rpr_ecosystem_provider_register(
    ReaperEcosystemRegistryV1 *registry,
    const ReaperEcosystemProviderDescriptorV1 *descriptor
) {
    const ReaperEcosystemPeerInfoV1 *peer;
    ReaperEcosystemProviderSlotV1 *slot;
    size_t id_bytes;

    if (registry == NULL || descriptor == NULL ||
        !valid_repository_id(descriptor->repository_id) ||
        descriptor->invoke == NULL ||
        descriptor->max_request_bytes == 0U ||
        descriptor->max_response_bytes == 0U) {
        return REAPER_ECOSYSTEM_INVALID_ARGUMENT;
    }
    if (!registry_valid(registry)) return REAPER_ECOSYSTEM_ABI_MISMATCH;
    if (descriptor->abi_version != REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION ||
        descriptor->struct_size < (uint32_t)sizeof(*descriptor)) {
        return REAPER_ECOSYSTEM_ABI_MISMATCH;
    }
    if ((descriptor->capabilities & ~REAPER_ECOSYSTEM_CAP_ALL) != 0U ||
        (descriptor->allowed_effects & ~REAPER_ECOSYSTEM_EFFECT_ALL) != 0U ||
        descriptor->max_request_bytes > REAPER_ECOSYSTEM_MAX_MESSAGE_BYTES ||
        descriptor->max_response_bytes > REAPER_ECOSYSTEM_MAX_MESSAGE_BYTES) {
        return REAPER_ECOSYSTEM_INVALID_ARGUMENT;
    }

    peer = rpr_ecosystem_peer_find(descriptor->repository_id);
    if (peer == NULL) return REAPER_ECOSYSTEM_UNKNOWN_REPOSITORY;
    if (descriptor->capabilities == 0U ||
        (descriptor->capabilities & ~peer->primary_capability) != 0U) {
        return REAPER_ECOSYSTEM_CAPABILITY_DENIED;
    }
    if (find_provider(registry, descriptor->repository_id) != NULL) {
        return REAPER_ECOSYSTEM_DUPLICATE_PROVIDER;
    }
    if (registry->provider_count >= REAPER_ECOSYSTEM_MAX_PROVIDERS) {
        return REAPER_ECOSYSTEM_REGISTRY_FULL;
    }

    id_bytes = strlen(descriptor->repository_id);
    slot = &registry->providers[registry->provider_count];
    memset(slot, 0, sizeof(*slot));
    memcpy(slot->repository_id, descriptor->repository_id, id_bytes + 1U);
    slot->capabilities = descriptor->capabilities;
    slot->allowed_effects = descriptor->allowed_effects;
    slot->max_request_bytes = descriptor->max_request_bytes;
    slot->max_response_bytes = descriptor->max_response_bytes;
    slot->invoke = descriptor->invoke;
    slot->provider_context = descriptor->provider_context;
    registry->provider_count++;
    return REAPER_ECOSYSTEM_OK;
}

ReaperEcosystemStatus rpr_ecosystem_invoke(
    const ReaperEcosystemRegistryV1 *registry,
    const char *repository_id,
    const ReaperEcosystemRequestV1 *request,
    uint64_t invocation_effect_grants,
    ReaperEcosystemResponseV1 *response
) {
    const ReaperEcosystemProviderSlotV1 *provider;
    ReaperEcosystemResponseV1 provider_response;
    int32_t provider_status;

    if (response == NULL) return REAPER_ECOSYSTEM_INVALID_ARGUMENT;
    if (response->struct_size < (uint32_t)sizeof(*response)) {
        return REAPER_ECOSYSTEM_ABI_MISMATCH;
    }
    response->status = REAPER_ECOSYSTEM_INVALID_ARGUMENT;
    response->provider_status = 0;
    response->output_bytes = 0U;

    if (registry == NULL || repository_id == NULL || request == NULL ||
        (request->input_bytes > 0U && request->input == NULL) ||
        (response->output_capacity > 0U && response->output == NULL)) {
        return REAPER_ECOSYSTEM_INVALID_ARGUMENT;
    }
    if (!registry_valid(registry) ||
        request->abi_version != REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION ||
        request->struct_size < (uint32_t)sizeof(*request) ||
        response->abi_version != REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION) {
        response->status = REAPER_ECOSYSTEM_ABI_MISMATCH;
        return response->status;
    }
    if (!valid_repository_id(repository_id)) {
        response->status = REAPER_ECOSYSTEM_UNKNOWN_REPOSITORY;
        return response->status;
    }
    if (request->capability == 0U ||
        (request->capability & (request->capability - UINT64_C(1))) != 0U ||
        (request->capability & ~REAPER_ECOSYSTEM_CAP_ALL) != 0U ||
        (request->required_effects & ~REAPER_ECOSYSTEM_EFFECT_ALL) != 0U) {
        response->status = REAPER_ECOSYSTEM_INVALID_ARGUMENT;
        return response->status;
    }
    if (rpr_ecosystem_peer_find(repository_id) == NULL) {
        response->status = REAPER_ECOSYSTEM_UNKNOWN_REPOSITORY;
        return response->status;
    }

    provider = find_provider(registry, repository_id);
    if (provider == NULL) {
        response->status = REAPER_ECOSYSTEM_PROVIDER_UNAVAILABLE;
        return response->status;
    }
    if ((provider->capabilities & request->capability) != request->capability) {
        response->status = REAPER_ECOSYSTEM_CAPABILITY_DENIED;
        return response->status;
    }
    if ((request->required_effects & ~provider->allowed_effects) != 0U ||
        (request->required_effects & ~invocation_effect_grants) != 0U) {
        response->status = REAPER_ECOSYSTEM_EFFECT_DENIED;
        return response->status;
    }
    if (request->input_bytes > provider->max_request_bytes) {
        response->status = REAPER_ECOSYSTEM_PAYLOAD_LIMIT;
        return response->status;
    }
    if (response->output_capacity > REAPER_ECOSYSTEM_MAX_MESSAGE_BYTES) {
        response->status = REAPER_ECOSYSTEM_PAYLOAD_LIMIT;
        return response->status;
    }

    provider_response = *response;
    if (provider_response.output_capacity > provider->max_response_bytes) {
        provider_response.output_capacity = provider->max_response_bytes;
    }
    provider_response.output_bytes = 0U;
    provider_response.provider_status = 0;
    provider_response.status = REAPER_ECOSYSTEM_OK;

    provider_status = provider->invoke(
        provider->provider_context, request, &provider_response
    );
    response->provider_status = provider_status;
    if (provider_status != 0) {
        response->status = REAPER_ECOSYSTEM_PROVIDER_FAILURE;
        return response->status;
    }
    if (provider_response.output != response->output ||
        provider_response.output_capacity >
            (response->output_capacity < provider->max_response_bytes
                ? response->output_capacity : provider->max_response_bytes) ||
        provider_response.output_bytes > provider_response.output_capacity) {
        response->status = REAPER_ECOSYSTEM_PROVIDER_RESPONSE_INVALID;
        return response->status;
    }

    response->output_bytes = provider_response.output_bytes;
    response->provider_status = provider_response.provider_status;
    response->status = REAPER_ECOSYSTEM_OK;
    return REAPER_ECOSYSTEM_OK;
}

ReaperEcosystemStatus rpr_ecosystem_invoke_capability(
    const ReaperEcosystemRegistryV1 *registry,
    const ReaperEcosystemRequestV1 *request,
    uint64_t invocation_effect_grants,
    ReaperEcosystemResponseV1 *response
) {
    const ReaperEcosystemPeerInfoV1 *owner = NULL;
    size_t index;

    if (request == NULL || request->capability == 0U ||
        (request->capability & (request->capability - UINT64_C(1))) != 0U) {
        if (response != NULL && response->struct_size >= (uint32_t)sizeof(*response)) {
            response->status = REAPER_ECOSYSTEM_INVALID_ARGUMENT;
            response->output_bytes = 0U;
        }
        return REAPER_ECOSYSTEM_INVALID_ARGUMENT;
    }
    for (index = 0U; index < kPeerCount; ++index) {
        if (kPeers[index].primary_capability == request->capability) {
            if (owner != NULL) {
                if (response != NULL && response->struct_size >= (uint32_t)sizeof(*response)) {
                    response->status = REAPER_ECOSYSTEM_AMBIGUOUS_CAPABILITY;
                    response->output_bytes = 0U;
                }
                return REAPER_ECOSYSTEM_AMBIGUOUS_CAPABILITY;
            }
            owner = &kPeers[index];
        }
    }
    if (owner == NULL) {
        if (response != NULL && response->struct_size >= (uint32_t)sizeof(*response)) {
            response->status = REAPER_ECOSYSTEM_CAPABILITY_DENIED;
            response->output_bytes = 0U;
        }
        return REAPER_ECOSYSTEM_CAPABILITY_DENIED;
    }
    return rpr_ecosystem_invoke(
        registry, owner->repository_id, request, invocation_effect_grants, response
    );
}

const char *rpr_ecosystem_status_name(ReaperEcosystemStatus status) {
    switch (status) {
        case REAPER_ECOSYSTEM_OK: return "ok";
        case REAPER_ECOSYSTEM_INVALID_ARGUMENT: return "invalid_argument";
        case REAPER_ECOSYSTEM_ABI_MISMATCH: return "abi_mismatch";
        case REAPER_ECOSYSTEM_UNKNOWN_REPOSITORY: return "unknown_repository";
        case REAPER_ECOSYSTEM_DUPLICATE_PROVIDER: return "duplicate_provider";
        case REAPER_ECOSYSTEM_REGISTRY_FULL: return "registry_full";
        case REAPER_ECOSYSTEM_CAPABILITY_DENIED: return "capability_denied";
        case REAPER_ECOSYSTEM_EFFECT_DENIED: return "effect_denied";
        case REAPER_ECOSYSTEM_PROVIDER_UNAVAILABLE: return "provider_unavailable";
        case REAPER_ECOSYSTEM_PAYLOAD_LIMIT: return "payload_limit";
        case REAPER_ECOSYSTEM_PROVIDER_FAILURE: return "provider_failure";
        case REAPER_ECOSYSTEM_PROVIDER_RESPONSE_INVALID: return "provider_response_invalid";
        case REAPER_ECOSYSTEM_AMBIGUOUS_CAPABILITY: return "ambiguous_capability";
        default: return "unknown_status";
    }
}
