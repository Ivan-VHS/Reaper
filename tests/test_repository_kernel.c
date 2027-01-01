#include "reaper/repository_kernel.h"
#include "reaper/ecosystem_addons.h"
#include "reaper/ecosystem_core.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

typedef struct TestProvider {
    uint32_t calls;
} TestProvider;

static int echo_provider(
    void *context,
    const ReaperRepositoryRequestV1 *request,
    ReaperRepositoryResponseV1 *response
) {
    TestProvider *provider = (TestProvider *)context;
    assert(provider != NULL);
    assert(request != NULL);
    assert(response != NULL);
    ++provider->calls;
    response->value = request->request_id;
    if (request->payload_bytes != 0U) {
        assert(response->output_capacity >= request->payload_bytes);
        memcpy(response->output, request->payload, request->payload_bytes);
        response->output_bytes = request->payload_bytes;
    }
    return 0;
}

static int oversized_provider(
    void *context,
    const ReaperRepositoryRequestV1 *request,
    ReaperRepositoryResponseV1 *response
) {
    (void)context;
    (void)request;
    response->output_bytes = response->output_capacity + 1U;
    return 0;
}

static ReaperRepositoryRequestV1 request_for(
    const char *repository_id,
    const char *operation_id,
    uint64_t effects
) {
    ReaperRepositoryRequestV1 request = {0};
    request.abi_version = REAPER_REPOSITORY_KERNEL_ABI_VERSION;
    request.struct_size = (uint32_t)sizeof(request);
    request.contract_version = REAPER_REPOSITORY_CONTRACT_VERSION;
    request.repository_id = repository_id;
    request.operation_id = operation_id;
    request.request_id = 17U;
    request.declared_effects = effects;
    request.granted_effects = effects;
    return request;
}

static ReaperRepositoryResponseV1 response_for(void *output, size_t capacity) {
    ReaperRepositoryResponseV1 response = {0};
    response.abi_version = REAPER_REPOSITORY_KERNEL_ABI_VERSION;
    response.struct_size = (uint32_t)sizeof(response);
    response.output = output;
    response.output_capacity = capacity;
    return response;
}

int main(void) {
    static const ReaperRepositoryOperationV1 operations[] = {
        { "hardware.profile.read", REAPER_REPOSITORY_EFFECT_STATE_READ, 64U },
        { "hardware.measure.run", REAPER_REPOSITORY_EFFECT_HARDWARE_READ |
            REAPER_REPOSITORY_EFFECT_RESEARCH_COMPUTE, 64U }
    };
    static const ReaperRepositoryOperationV1 oversized_operations[] = {
        { "hardware.profile.read", REAPER_REPOSITORY_EFFECT_STATE_READ, 64U }
    };
    TestProvider provider_context = {0U};
    ReaperRepositoryProviderV1 provider = {
        REAPER_REPOSITORY_KERNEL_ABI_VERSION,
        (uint32_t)sizeof(ReaperRepositoryProviderV1),
        REAPER_REPOSITORY_CONTRACT_VERSION,
        "pytyliki",
        operations,
        sizeof(operations) / sizeof(operations[0]),
        echo_provider,
        &provider_context
    };
    ReaperRepositoryKernelV1 kernel;
    ReaperRepositoryRequestV1 request;
    ReaperRepositoryResponseV1 response;
    const ReaperRepositoryDescriptorV1 *descriptor;
    uint8_t output[16] = {0U};

    reaper_repository_kernel_init_v1(&kernel);
    assert(reaper_repository_count_v1() == 13U);
    assert(rpr_ecosystem_addon_count() == 13U);
    assert(rpr_core_subsystem_count() == 13U);
    assert(rpr_ecosystem_addon_find("reaper.addon.reaper") != NULL);
    assert(rpr_ecosystem_addon_find("reaper.addon.hope_you_rise") != NULL);
    assert(rpr_core_has_subsystem("language_toolchain"));
    assert(rpr_core_has_subsystem("game_engine"));
    assert(reaper_repository_at_v1(0U) != NULL);
    assert(reaper_repository_at_v1(12U) != NULL);
    assert(reaper_repository_at_v1(13U) == NULL);
    assert(reaper_repository_find_v1("hope-you-rise") != NULL);
    assert(reaper_repository_find_v1("unknown") == NULL);
    assert(reaper_repository_find_v1("../dak") == NULL);
    assert(kernel.provider_count == 0U);

    /* Reaper does not invent a provider: an unregistered peer is unavailable. */
    request = request_for("dak", "kernel.status.read", REAPER_REPOSITORY_EFFECT_STATE_READ);
    response = response_for(output, sizeof output);
    assert(reaper_repository_call_v1(&kernel, &request, &response) ==
        REAPER_REPOSITORY_PROVIDER_UNAVAILABLE);

    assert(reaper_repository_provider_register_v1(&kernel, &provider) == REAPER_REPOSITORY_OK);
    assert(reaper_repository_provider_available_v1(&kernel, "pytyliki") == 1);
    assert(kernel.provider_count == 1U);
    assert(reaper_repository_provider_register_v1(&kernel, &provider) ==
        REAPER_REPOSITORY_DUPLICATE_PROVIDER);

    request = request_for("pytyliki", "hardware.profile.read",
        REAPER_REPOSITORY_EFFECT_STATE_READ);
    request.payload = "profile";
    request.payload_bytes = 7U;
    response = response_for(output, sizeof output);
    assert(reaper_repository_call_v1(&kernel, &request, &response) == REAPER_REPOSITORY_OK);
    assert(response.value == request.request_id);
    assert(response.output_bytes == 7U);
    assert(memcmp(output, "profile", 7U) == 0);
    assert(provider_context.calls == 1U);

    request.granted_effects = 0U;
    response = response_for(output, sizeof output);
    assert(reaper_repository_call_v1(&kernel, &request, &response) ==
        REAPER_REPOSITORY_EFFECT_DENIED);
    assert(provider_context.calls == 1U);

    request = request_for("pytyliki", "hardware.profile.read",
        REAPER_REPOSITORY_EFFECT_STATE_READ);
    response = response_for(NULL, 1U);
    assert(reaper_repository_call_v1(&kernel, &request, &response) ==
        REAPER_REPOSITORY_RESPONSE_LIMIT);
    assert(provider_context.calls == 1U);

    response = response_for(output, REAPER_REPOSITORY_PAYLOAD_MAX_BYTES + 1U);
    assert(reaper_repository_call_v1(&kernel, &request, &response) ==
        REAPER_REPOSITORY_RESPONSE_LIMIT);
    assert(provider_context.calls == 1U);

    request = request_for("pytyliki", "hardware.profile.read",
        REAPER_REPOSITORY_EFFECT_HARDWARE_READ);
    response = response_for(output, sizeof output);
    assert(reaper_repository_call_v1(&kernel, &request, &response) ==
        REAPER_REPOSITORY_EFFECT_MISMATCH);

    request = request_for("pytyliki", "hardware.unknown",
        REAPER_REPOSITORY_EFFECT_STATE_READ);
    response = response_for(output, sizeof output);
    assert(reaper_repository_call_v1(&kernel, &request, &response) ==
        REAPER_REPOSITORY_UNKNOWN_OPERATION);

    request = request_for("pytyliki", "hardware.profile.read",
        REAPER_REPOSITORY_EFFECT_STATE_READ);
    request.payload = output;
    request.payload_bytes = 65U;
    response = response_for(output, sizeof output);
    assert(reaper_repository_call_v1(&kernel, &request, &response) ==
        REAPER_REPOSITORY_PAYLOAD_LIMIT);

    request = request_for("pytyliki", "hardware.profile.read",
        REAPER_REPOSITORY_EFFECT_STATE_READ);
    request.contract_version = 2U;
    response = response_for(output, sizeof output);
    assert(reaper_repository_call_v1(&kernel, &request, &response) ==
        REAPER_REPOSITORY_CONTRACT_MISMATCH);

    descriptor = reaper_repository_find_v1("pytyliki");
    assert(descriptor != NULL);
    assert((descriptor->allowed_effects & REAPER_REPOSITORY_EFFECT_HARDWARE_READ) != 0U);

    assert(reaper_repository_provider_unregister_v1(&kernel, "pytyliki") ==
        REAPER_REPOSITORY_OK);
    assert(reaper_repository_provider_available_v1(&kernel, "pytyliki") == 0);
    assert(kernel.provider_count == 0U);
    assert(reaper_repository_provider_unregister_v1(&kernel, "pytyliki") ==
        REAPER_REPOSITORY_PROVIDER_UNAVAILABLE);

    provider.operations = oversized_operations;
    provider.operation_count = sizeof(oversized_operations) / sizeof(oversized_operations[0]);
    provider.invoke = oversized_provider;
    assert(reaper_repository_provider_register_v1(&kernel, &provider) == REAPER_REPOSITORY_OK);
    request = request_for("pytyliki", "hardware.profile.read",
        REAPER_REPOSITORY_EFFECT_STATE_READ);
    response = response_for(output, sizeof output);
    assert(reaper_repository_call_v1(&kernel, &request, &response) ==
        REAPER_REPOSITORY_RESPONSE_LIMIT);

    provider.repository_id = "unregistered";
    assert(reaper_repository_provider_register_v1(&kernel, &provider) ==
        REAPER_REPOSITORY_UNKNOWN_REPOSITORY);

    assert(reaper_repository_provider_unregister_v1(&kernel, "pytyliki") ==
        REAPER_REPOSITORY_OK);
    provider.repository_id = "pytyliki";
    provider.operations = operations;
    provider.operation_count = sizeof(operations) / sizeof(operations[0]);
    provider.invoke = echo_provider;
    provider.operations = NULL;
    assert(reaper_repository_provider_register_v1(&kernel, &provider) ==
        REAPER_REPOSITORY_INVALID_PROVIDER);

    assert(strcmp(reaper_repository_status_name(REAPER_REPOSITORY_OK), "ok") == 0);
    return 0;
}
