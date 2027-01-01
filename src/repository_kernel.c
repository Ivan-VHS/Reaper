#include "reaper/repository_kernel.h"

#include <string.h>

#define REPOSITORY_EFFECTS_READ_WRITE \
    (REAPER_REPOSITORY_EFFECT_STATE_READ | REAPER_REPOSITORY_EFFECT_STATE_WRITE)
#define REPOSITORY_EFFECTS_BUILD (REAPER_REPOSITORY_EFFECT_BUILD)
#define REPOSITORY_EFFECTS_PROCESS (REAPER_REPOSITORY_EFFECT_PROCESS_EXECUTE)
#define REPOSITORY_EFFECTS_NETWORK (REAPER_REPOSITORY_EFFECT_NETWORK)
#define REPOSITORY_EFFECTS_HARDWARE_READ (REAPER_REPOSITORY_EFFECT_HARDWARE_READ)
#define REPOSITORY_EFFECTS_HARDWARE_WRITE (REAPER_REPOSITORY_EFFECT_HARDWARE_WRITE)
#define REPOSITORY_EFFECTS_MEDIA (REAPER_REPOSITORY_EFFECT_MEDIA_RENDER)

static const ReaperRepositoryDescriptorV1 kRepositories[] = {
    {
        "reaper", "Ivan-VHS/Reaper", "Canonical language, compiler, Studio and cross-domain orchestration",
        REPOSITORY_EFFECTS_READ_WRITE | REPOSITORY_EFFECTS_PROCESS |
            REPOSITORY_EFFECTS_NETWORK | REPOSITORY_EFFECTS_BUILD |
            REAPER_REPOSITORY_EFFECT_PUBLISH
    },
    {
        "dak", "Ivan-VHS/DAK", "Operating-system kernel, DABI64, services and desktop platform",
        REPOSITORY_EFFECTS_READ_WRITE | REPOSITORY_EFFECTS_PROCESS |
            REPOSITORY_EFFECTS_HARDWARE_READ | REPOSITORY_EFFECTS_HARDWARE_WRITE |
            REAPER_REPOSITORY_EFFECT_KERNEL_PRIVILEGE | REPOSITORY_EFFECTS_BUILD
    },
    {
        "pytyliki", "Ivan-VHS/Pytyliki", "Bounded native hardware, processor and memory mechanisms",
        REAPER_REPOSITORY_EFFECT_STATE_READ | REPOSITORY_EFFECTS_HARDWARE_READ |
            REAPER_REPOSITORY_EFFECT_RESEARCH_COMPUTE | REPOSITORY_EFFECTS_BUILD
    },
    {
        "oplague", "Ivan-VHS/OPlague", "Device inventory, driver package evidence and guarded lifecycle",
        REPOSITORY_EFFECTS_READ_WRITE | REPOSITORY_EFFECTS_PROCESS |
            REPOSITORY_EFFECTS_HARDWARE_READ | REPOSITORY_EFFECTS_HARDWARE_WRITE |
            REAPER_REPOSITORY_EFFECT_RESEARCH_COMPUTE | REPOSITORY_EFFECTS_BUILD
    },
    {
        "ventusample", "Ivan-VHS/VentuSample", "Audio authoring, generation, DSP, rendering and playback",
        REPOSITORY_EFFECTS_READ_WRITE | REAPER_REPOSITORY_EFFECT_AUDIO_RENDER |
            REAPER_REPOSITORY_EFFECT_RESEARCH_COMPUTE | REPOSITORY_EFFECTS_BUILD
    },
    {
        "kaskad", "Ivan-VHS/Kaskad", "Exact mathematics, research claims and reproducible computation",
        REPOSITORY_EFFECTS_READ_WRITE | REAPER_REPOSITORY_EFFECT_RESEARCH_COMPUTE |
            REPOSITORY_EFFECTS_BUILD
    },
    {
        "sam", "Ivan-VHS/SAM", "Review evidence, merge policy, queue planning and guarded GitHub actuation",
        REPOSITORY_EFFECTS_READ_WRITE | REPOSITORY_EFFECTS_NETWORK |
            REAPER_REPOSITORY_EFFECT_GIT_ACTUATION | REPOSITORY_EFFECTS_BUILD
    },
    {
        "kungen", "Ivan-VHS/Kungen", "Curriculum, editorial knowledge, safety and publishing workflow",
        REPOSITORY_EFFECTS_READ_WRITE | REAPER_REPOSITORY_EFFECT_PUBLISH |
            REPOSITORY_EFFECTS_BUILD
    },
    {
        "potreby", "Ivan-VHS/Potreby", "Deterministic fighting-game rules, assets and gameplay simulation",
        REPOSITORY_EFFECTS_READ_WRITE | REAPER_REPOSITORY_EFFECT_SIMULATION |
            REPOSITORY_EFFECTS_MEDIA | REAPER_REPOSITORY_EFFECT_PUBLISH | REPOSITORY_EFFECTS_BUILD
    },
    {
        "dind", "Ivan-VHS/DIND", "Creative briefs, scene and shot plans, job graphs and media delivery",
        REPOSITORY_EFFECTS_READ_WRITE | REPOSITORY_EFFECTS_PROCESS |
            REPOSITORY_EFFECTS_NETWORK | REPOSITORY_EFFECTS_MEDIA |
            REAPER_REPOSITORY_EFFECT_PUBLISH | REPOSITORY_EFFECTS_BUILD
    },
    {
        "noi", "Ivan-VHS/Noi", "Local media playback, image review, looks, lenses and motion tools",
        REPOSITORY_EFFECTS_READ_WRITE | REPOSITORY_EFFECTS_PROCESS |
            REPOSITORY_EFFECTS_MEDIA | REPOSITORY_EFFECTS_BUILD
    },
    {
        "builder-upt", "Ivan-VHS/Builder-UPT", "Toolchain discovery, guarded build execution and artifact packaging",
        REPOSITORY_EFFECTS_READ_WRITE | REPOSITORY_EFFECTS_PROCESS |
            REPOSITORY_EFFECTS_BUILD
    },
    {
        "hope-you-rise", "Ivan-VHS/HopeYouRise", "Reusable deterministic game-engine runtime and rendering foundation",
        REPOSITORY_EFFECTS_READ_WRITE | REPOSITORY_EFFECTS_HARDWARE_READ |
            REPOSITORY_EFFECTS_MEDIA | REAPER_REPOSITORY_EFFECT_SIMULATION |
            REPOSITORY_EFFECTS_BUILD
    }
};

static size_t repository_length(const char *text, size_t maximum) {
    size_t length = 0U;
    if (text == NULL) return maximum + 1U;
    while (length <= maximum && text[length] != '\0') ++length;
    return length;
}

static int valid_identifier(const char *text, size_t maximum) {
    size_t index;
    const size_t length = repository_length(text, maximum);
    if (length == 0U || length > maximum) return 0;
    for (index = 0U; index < length; ++index) {
        const unsigned char value = (unsigned char)text[index];
        if (!((value >= (unsigned char)'a' && value <= (unsigned char)'z') ||
              (value >= (unsigned char)'0' && value <= (unsigned char)'9') ||
              value == (unsigned char)'-' || value == (unsigned char)'_' ||
              value == (unsigned char)'.'))
            return 0;
    }
    return 1;
}

static size_t repository_index(const char *repository_id) {
    size_t index;
    if (!valid_identifier(repository_id, 64U)) return REAPER_REPOSITORY_PROVIDER_MAX;
    for (index = 0U; index < reaper_repository_count_v1(); ++index) {
        if (strcmp(kRepositories[index].id, repository_id) == 0) return index;
    }
    return REAPER_REPOSITORY_PROVIDER_MAX;
}

static int kernel_valid(const ReaperRepositoryKernelV1 *kernel) {
    return kernel != NULL &&
        kernel->abi_version == REAPER_REPOSITORY_KERNEL_ABI_VERSION &&
        kernel->struct_size >= sizeof(*kernel) &&
        kernel->provider_count <= REAPER_REPOSITORY_PROVIDER_MAX;
}


void reaper_repository_kernel_init_v1(ReaperRepositoryKernelV1 *kernel) {
    if (kernel == NULL) return;
    memset(kernel, 0, sizeof(*kernel));
    kernel->abi_version = REAPER_REPOSITORY_KERNEL_ABI_VERSION;
    kernel->struct_size = (uint32_t)sizeof(*kernel);
}

size_t reaper_repository_count_v1(void) {
    return sizeof(kRepositories) / sizeof(kRepositories[0]);
}

const ReaperRepositoryDescriptorV1 *reaper_repository_at_v1(size_t index) {
    if (index >= reaper_repository_count_v1()) return NULL;
    return &kRepositories[index];
}

const ReaperRepositoryDescriptorV1 *reaper_repository_find_v1(const char *repository_id) {
    const size_t index = repository_index(repository_id);
    if (index >= reaper_repository_count_v1()) return NULL;
    return &kRepositories[index];
}

ReaperRepositoryStatus reaper_repository_provider_register_v1(
    ReaperRepositoryKernelV1 *kernel,
    const ReaperRepositoryProviderV1 *provider
) {
    const ReaperRepositoryDescriptorV1 *repository;
    size_t index;
    size_t operation_index;

    if (!kernel_valid(kernel) || provider == NULL) return REAPER_REPOSITORY_INVALID_ARGUMENT;
    if (provider->abi_version != REAPER_REPOSITORY_KERNEL_ABI_VERSION ||
        provider->struct_size < sizeof(*provider))
        return REAPER_REPOSITORY_ABI_MISMATCH;
    if (provider->contract_version != REAPER_REPOSITORY_CONTRACT_VERSION ||
        provider->invoke == NULL || provider->operations == NULL ||
        provider->operation_count == 0U ||
        provider->operation_count > REAPER_REPOSITORY_OPERATION_MAX)
        return REAPER_REPOSITORY_INVALID_PROVIDER;

    repository = reaper_repository_find_v1(provider->repository_id);
    if (repository == NULL) return REAPER_REPOSITORY_UNKNOWN_REPOSITORY;
    index = repository_index(provider->repository_id);
    if (kernel->providers[index].repository_id != NULL)
        return REAPER_REPOSITORY_DUPLICATE_PROVIDER;

    for (operation_index = 0U; operation_index < provider->operation_count; ++operation_index) {
        const ReaperRepositoryOperationV1 *operation = &provider->operations[operation_index];
        size_t previous_index;
        if (!valid_identifier(operation->id, REAPER_REPOSITORY_OPERATION_ID_MAX_BYTES) ||
            operation->max_payload_bytes > REAPER_REPOSITORY_PAYLOAD_MAX_BYTES ||
            (operation->required_effects & ~REAPER_REPOSITORY_EFFECT_KNOWN) != 0U ||
            (operation->required_effects & ~repository->allowed_effects) != 0U)
            return REAPER_REPOSITORY_INVALID_PROVIDER;
        for (previous_index = 0U; previous_index < operation_index; ++previous_index) {
            if (strcmp(provider->operations[previous_index].id, operation->id) == 0)
                return REAPER_REPOSITORY_INVALID_PROVIDER;
        }
    }

    kernel->providers[index] = *provider;
    ++kernel->provider_count;
    return REAPER_REPOSITORY_OK;
}

ReaperRepositoryStatus reaper_repository_provider_unregister_v1(
    ReaperRepositoryKernelV1 *kernel,
    const char *repository_id
) {
    const size_t index = repository_index(repository_id);
    if (!kernel_valid(kernel)) return REAPER_REPOSITORY_INVALID_ARGUMENT;
    if (index >= reaper_repository_count_v1()) return REAPER_REPOSITORY_UNKNOWN_REPOSITORY;
    if (kernel->providers[index].repository_id == NULL)
        return REAPER_REPOSITORY_PROVIDER_UNAVAILABLE;
    memset(&kernel->providers[index], 0, sizeof(kernel->providers[index]));
    --kernel->provider_count;
    return REAPER_REPOSITORY_OK;
}

int reaper_repository_provider_available_v1(
    const ReaperRepositoryKernelV1 *kernel,
    const char *repository_id
) {
    const size_t index = repository_index(repository_id);
    return kernel_valid(kernel) && index < reaper_repository_count_v1() &&
        kernel->providers[index].repository_id != NULL;
}

ReaperRepositoryStatus reaper_repository_call_v1(
    ReaperRepositoryKernelV1 *kernel,
    const ReaperRepositoryRequestV1 *request,
    ReaperRepositoryResponseV1 *response
) {
    const ReaperRepositoryDescriptorV1 *repository;
    const ReaperRepositoryProviderV1 *provider;
    const ReaperRepositoryOperationV1 *operation = NULL;
    const size_t repository_slot = request == NULL
        ? REAPER_REPOSITORY_PROVIDER_MAX : repository_index(request->repository_id);
    size_t index;
    void *output;
    size_t output_capacity;
    int provider_result;

    if (response == NULL) return REAPER_REPOSITORY_INVALID_ARGUMENT;
    if (response->abi_version != REAPER_REPOSITORY_KERNEL_ABI_VERSION ||
        response->struct_size < sizeof(*response))
        return REAPER_REPOSITORY_ABI_MISMATCH;
    response->status = REAPER_REPOSITORY_INVALID_ARGUMENT;
    response->provider_status = 0;
    response->value = 0U;
    response->output_bytes = 0U;
    if ((response->output_capacity > 0U && response->output == NULL) ||
        response->output_capacity > REAPER_REPOSITORY_PAYLOAD_MAX_BYTES) {
        response->status = REAPER_REPOSITORY_RESPONSE_LIMIT;
        return response->status;
    }

    if (!kernel_valid(kernel) || request == NULL) return response->status;
    if (request->abi_version != REAPER_REPOSITORY_KERNEL_ABI_VERSION ||
        request->struct_size < sizeof(*request)) {
        response->status = REAPER_REPOSITORY_ABI_MISMATCH;
        return response->status;
    }
    if (request->contract_version != REAPER_REPOSITORY_CONTRACT_VERSION) {
        response->status = REAPER_REPOSITORY_CONTRACT_MISMATCH;
        return response->status;
    }
    if (request->request_id == 0U ||
        !valid_identifier(request->operation_id, REAPER_REPOSITORY_OPERATION_ID_MAX_BYTES) ||
        (request->declared_effects & ~REAPER_REPOSITORY_EFFECT_KNOWN) != 0U ||
        (request->granted_effects & ~REAPER_REPOSITORY_EFFECT_KNOWN) != 0U ||
        (request->payload_bytes > 0U && request->payload == NULL) ||
        request->payload_bytes > REAPER_REPOSITORY_PAYLOAD_MAX_BYTES)
        return response->status;

    if (repository_slot >= reaper_repository_count_v1()) {
        response->status = request->repository_id == NULL
            ? REAPER_REPOSITORY_INVALID_ARGUMENT : REAPER_REPOSITORY_UNKNOWN_REPOSITORY;
        return response->status;
    }
    repository = &kRepositories[repository_slot];
    provider = &kernel->providers[repository_slot];
    if (provider->repository_id == NULL) {
        response->status = REAPER_REPOSITORY_PROVIDER_UNAVAILABLE;
        return response->status;
    }

    for (index = 0U; index < provider->operation_count; ++index) {
        if (strcmp(provider->operations[index].id, request->operation_id) == 0) {
            operation = &provider->operations[index];
            break;
        }
    }
    if (operation == NULL) {
        response->status = REAPER_REPOSITORY_UNKNOWN_OPERATION;
        return response->status;
    }
    if (request->declared_effects != operation->required_effects) {
        response->status = REAPER_REPOSITORY_EFFECT_MISMATCH;
        return response->status;
    }
    if ((operation->required_effects & ~repository->allowed_effects) != 0U ||
        (operation->required_effects & ~request->granted_effects) != 0U) {
        response->status = REAPER_REPOSITORY_EFFECT_DENIED;
        return response->status;
    }
    if (request->payload_bytes > operation->max_payload_bytes) {
        response->status = REAPER_REPOSITORY_PAYLOAD_LIMIT;
        return response->status;
    }

    output = response->output;
    output_capacity = response->output_capacity;
    provider_result = provider->invoke(provider->context, request, response);
    if (response->output != output || response->output_capacity != output_capacity) {
        response->output = output;
        response->output_capacity = output_capacity;
        response->output_bytes = 0U;
        response->status = REAPER_REPOSITORY_PROVIDER_FAILURE;
        return response->status;
    }
    if (response->output_bytes > output_capacity) {
        response->output_bytes = 0U;
        response->status = REAPER_REPOSITORY_RESPONSE_LIMIT;
        return response->status;
    }
    if (provider_result != 0) {
        response->status = REAPER_REPOSITORY_PROVIDER_FAILURE;
        return response->status;
    }

    response->status = REAPER_REPOSITORY_OK;
    return response->status;
}

const char *reaper_repository_status_name(ReaperRepositoryStatus status) {
    switch (status) {
        case REAPER_REPOSITORY_OK: return "ok";
        case REAPER_REPOSITORY_INVALID_ARGUMENT: return "invalid-argument";
        case REAPER_REPOSITORY_ABI_MISMATCH: return "abi-mismatch";
        case REAPER_REPOSITORY_UNKNOWN_REPOSITORY: return "unknown-repository";
        case REAPER_REPOSITORY_PROVIDER_UNAVAILABLE: return "provider-unavailable";
        case REAPER_REPOSITORY_DUPLICATE_PROVIDER: return "duplicate-provider";
        case REAPER_REPOSITORY_INVALID_PROVIDER: return "invalid-provider";
        case REAPER_REPOSITORY_UNKNOWN_OPERATION: return "unknown-operation";
        case REAPER_REPOSITORY_CONTRACT_MISMATCH: return "contract-mismatch";
        case REAPER_REPOSITORY_EFFECT_MISMATCH: return "effect-mismatch";
        case REAPER_REPOSITORY_EFFECT_DENIED: return "effect-denied";
        case REAPER_REPOSITORY_PAYLOAD_LIMIT: return "payload-limit";
        case REAPER_REPOSITORY_PROVIDER_FAILURE: return "provider-failure";
        case REAPER_REPOSITORY_RESPONSE_LIMIT: return "response-limit";
        default: return "unknown-status";
    }
}
