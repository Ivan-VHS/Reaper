#include "reaper/ecosystem_provider.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;

#define CHECK(condition, label) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "FAIL: %s (line %d)\n", label, __LINE__); \
        failures++; \
    } \
} while (0)

static int32_t echo_provider(
    void *context,
    const ReaperEcosystemRequestV1 *request,
    ReaperEcosystemResponseV1 *response
) {
    (void)context;
    if (request->input_bytes > response->output_capacity) return 17;
    if (request->input_bytes > 0U) {
        (void)memcpy(response->output, request->input, request->input_bytes);
    }
    response->output_bytes = request->input_bytes;
    return 0;
}

static int32_t failing_provider(
    void *context,
    const ReaperEcosystemRequestV1 *request,
    ReaperEcosystemResponseV1 *response
) {
    (void)context;
    (void)request;
    (void)response;
    return 23;
}

static int32_t oversized_provider(
    void *context,
    const ReaperEcosystemRequestV1 *request,
    ReaperEcosystemResponseV1 *response
) {
    (void)context;
    (void)request;
    response->output_bytes = response->output_capacity + 1U;
    return 0;
}

static ReaperEcosystemProviderDescriptorV1 descriptor(
    const char *repository_id,
    uint64_t capability,
    uint64_t effects,
    ReaperEcosystemInvokeFn invoke
) {
    ReaperEcosystemProviderDescriptorV1 value;
    memset(&value, 0, sizeof(value));
    value.abi_version = REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION;
    value.struct_size = (uint32_t)sizeof(value);
    value.repository_id = repository_id;
    value.capabilities = capability;
    value.allowed_effects = effects;
    value.max_request_bytes = 64U;
    value.max_response_bytes = 64U;
    value.invoke = invoke;
    return value;
}

static ReaperEcosystemRequestV1 request(
    uint64_t capability,
    uint64_t effects,
    const void *input,
    size_t input_bytes
) {
    ReaperEcosystemRequestV1 value;
    memset(&value, 0, sizeof(value));
    value.abi_version = REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION;
    value.struct_size = (uint32_t)sizeof(value);
    value.request_id = UINT64_C(42);
    value.capability = capability;
    value.required_effects = effects;
    value.input = input;
    value.input_bytes = input_bytes;
    return value;
}

static ReaperEcosystemResponseV1 response(void *output, size_t capacity) {
    ReaperEcosystemResponseV1 value;
    memset(&value, 0, sizeof(value));
    value.abi_version = REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION;
    value.struct_size = (uint32_t)sizeof(value);
    value.output = output;
    value.output_capacity = capacity;
    return value;
}

static void test_inventory(void) {
    size_t index;
    CHECK(rpr_ecosystem_peer_count() == 12U, "twelve peers are in the Reaper portfolio");
    CHECK(rpr_ecosystem_peer_at(0U) != NULL, "first peer exists");
    CHECK(rpr_ecosystem_peer_at(12U) == NULL, "out-of-range peer lookup is null");
    CHECK(rpr_ecosystem_peer_find("hope-you-rise") != NULL, "HopeYouRise is registered");
    CHECK(rpr_ecosystem_peer_find("unknown-project") == NULL, "unknown project is rejected");
    for (index = 0U; index < rpr_ecosystem_peer_count(); ++index) {
        const ReaperEcosystemPeerInfoV1 *peer = rpr_ecosystem_peer_at(index);
        CHECK(peer != NULL && peer->repository_id != NULL, "every peer has an identity");
        CHECK(peer != NULL && peer->primary_capability != 0U, "every peer has a primary capability");
    }
}

static void test_register_and_dispatch(void) {
    ReaperEcosystemRegistryV1 registry;
    ReaperEcosystemProviderDescriptorV1 provider = descriptor(
        "ventusample",
        REAPER_ECOSYSTEM_CAP_VENTUSAMPLE_AUDIO,
        REAPER_ECOSYSTEM_EFFECT_FILESYSTEM_READ,
        echo_provider
    );
    const char input[] = "seeded-audio-request";
    char output[64] = {0};
    ReaperEcosystemRequestV1 call = request(
        REAPER_ECOSYSTEM_CAP_VENTUSAMPLE_AUDIO, 0U, input, sizeof(input)
    );
    ReaperEcosystemResponseV1 result = response(output, sizeof(output));

    rpr_ecosystem_registry_init(&registry);
    CHECK(registry.abi_version == REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION, "registry ABI is initialized");
    CHECK(rpr_ecosystem_registered_provider_count(&registry) == 0U, "registry starts empty");
    CHECK(!rpr_ecosystem_provider_is_registered(&registry, "ventusample"), "metadata is not mistaken for a live provider");
    CHECK(rpr_ecosystem_provider_register(&registry, &provider) == REAPER_ECOSYSTEM_OK, "provider registers");
    CHECK(rpr_ecosystem_provider_register(&registry, &provider) == REAPER_ECOSYSTEM_DUPLICATE_PROVIDER, "duplicate registration is rejected");
    CHECK(rpr_ecosystem_provider_is_registered(&registry, "ventusample"), "registered provider is discoverable");
    CHECK(rpr_ecosystem_registered_provider_count(&registry) == 1U, "provider count is updated");

    CHECK(rpr_ecosystem_invoke(
        &registry, "ventusample", &call, 0U, &result
    ) == REAPER_ECOSYSTEM_OK, "direct repository dispatch succeeds");
    CHECK(result.output_bytes == sizeof(input), "provider output length is returned");
    CHECK(memcmp(output, input, sizeof(input)) == 0, "provider output bytes are preserved");

    memset(output, 0, sizeof(output));
    result = response(output, sizeof(output));
    CHECK(rpr_ecosystem_invoke_capability(
        &registry, &call, 0U, &result
    ) == REAPER_ECOSYSTEM_OK, "capability dispatch uses the canonical router");
    CHECK(result.output_bytes == sizeof(input), "capability dispatch returns the output length");
}

static void test_fail_closed_routing_and_effects(void) {
    ReaperEcosystemRegistryV1 registry;
    ReaperEcosystemProviderDescriptorV1 provider = descriptor(
        "ventusample",
        REAPER_ECOSYSTEM_CAP_VENTUSAMPLE_AUDIO,
        REAPER_ECOSYSTEM_EFFECT_FILESYSTEM_READ,
        echo_provider
    );
    char output[64] = {0};
    const char payload[] = "request";
    ReaperEcosystemResponseV1 result = response(output, sizeof(output));
    ReaperEcosystemRequestV1 call = request(
        REAPER_ECOSYSTEM_CAP_VENTUSAMPLE_AUDIO, 0U, payload, sizeof(payload)
    );

    rpr_ecosystem_registry_init(&registry);
    CHECK(rpr_ecosystem_invoke(
        &registry, "ventusample", &call, 0U, &result
    ) == REAPER_ECOSYSTEM_PROVIDER_UNAVAILABLE, "unregistered provider fails closed");

    CHECK(rpr_ecosystem_provider_register(&registry, &provider) == REAPER_ECOSYSTEM_OK, "provider for effect test registers");
    call.capability = REAPER_ECOSYSTEM_CAP_DAK_SYSTEM;
    CHECK(rpr_ecosystem_invoke(
        &registry, "ventusample", &call, REAPER_ECOSYSTEM_EFFECT_ALL, &result
    ) == REAPER_ECOSYSTEM_CAPABILITY_DENIED, "provider cannot impersonate another capability");

    call.capability = REAPER_ECOSYSTEM_CAP_VENTUSAMPLE_AUDIO;
    call.required_effects = REAPER_ECOSYSTEM_EFFECT_FILESYSTEM_READ;
    CHECK(rpr_ecosystem_invoke(
        &registry, "ventusample", &call, 0U, &result
    ) == REAPER_ECOSYSTEM_EFFECT_DENIED, "effects need per-call host grants");
    CHECK(rpr_ecosystem_invoke(
        &registry, "ventusample", &call,
        REAPER_ECOSYSTEM_EFFECT_FILESYSTEM_READ, &result
    ) == REAPER_ECOSYSTEM_OK, "declared effects run when explicitly granted");

    CHECK(rpr_ecosystem_invoke(
        &registry, "not-a-repository", &call,
        REAPER_ECOSYSTEM_EFFECT_ALL, &result
    ) == REAPER_ECOSYSTEM_UNKNOWN_REPOSITORY, "unknown repository routing fails");
}

static void test_limits_and_provider_failures(void) {
    ReaperEcosystemRegistryV1 registry;
    ReaperEcosystemProviderDescriptorV1 provider = descriptor(
        "kaskad", REAPER_ECOSYSTEM_CAP_KASKAD_RESEARCH, 0U, echo_provider
    );
    char output[16] = {0};
    char large_input[65] = {0};
    ReaperEcosystemResponseV1 result = response(output, sizeof(output));
    ReaperEcosystemRequestV1 call = request(
        REAPER_ECOSYSTEM_CAP_KASKAD_RESEARCH, 0U, large_input, sizeof(large_input)
    );

    rpr_ecosystem_registry_init(&registry);
    CHECK(rpr_ecosystem_provider_register(&registry, &provider) == REAPER_ECOSYSTEM_OK, "bounded provider registers");
    CHECK(rpr_ecosystem_invoke(
        &registry, "kaskad", &call, 0U, &result
    ) == REAPER_ECOSYSTEM_PAYLOAD_LIMIT, "oversized input is rejected before provider call");

    provider = descriptor("sam", REAPER_ECOSYSTEM_CAP_SAM_DELIVERY, 0U, failing_provider);
    CHECK(rpr_ecosystem_provider_register(&registry, &provider) == REAPER_ECOSYSTEM_OK, "failing provider registers");
    call = request(REAPER_ECOSYSTEM_CAP_SAM_DELIVERY, 0U, NULL, 0U);
    result = response(output, sizeof(output));
    CHECK(rpr_ecosystem_invoke(
        &registry, "sam", &call, 0U, &result
    ) == REAPER_ECOSYSTEM_PROVIDER_FAILURE, "provider errors are normalized");
    CHECK(result.provider_status == 23, "provider-specific status is preserved");

    provider = descriptor("dak", REAPER_ECOSYSTEM_CAP_DAK_SYSTEM, 0U, oversized_provider);
    CHECK(rpr_ecosystem_provider_register(&registry, &provider) == REAPER_ECOSYSTEM_OK, "response test provider registers");
    call = request(REAPER_ECOSYSTEM_CAP_DAK_SYSTEM, 0U, NULL, 0U);
    result = response(output, sizeof(output));
    CHECK(rpr_ecosystem_invoke(
        &registry, "dak", &call, 0U, &result
    ) == REAPER_ECOSYSTEM_PROVIDER_RESPONSE_INVALID, "provider cannot report output beyond the supplied buffer");
}

static void test_descriptor_validation(void) {
    ReaperEcosystemRegistryV1 registry;
    ReaperEcosystemProviderDescriptorV1 provider = descriptor(
        "hope-you-rise", REAPER_ECOSYSTEM_CAP_HOPE_YOU_RISE, 0U, echo_provider
    );

    rpr_ecosystem_registry_init(&registry);
    provider.abi_version = 99U;
    CHECK(rpr_ecosystem_provider_register(&registry, &provider) == REAPER_ECOSYSTEM_ABI_MISMATCH, "wrong provider ABI is rejected");

    provider.abi_version = REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION;
    provider.capabilities = REAPER_ECOSYSTEM_CAP_VENTUSAMPLE_AUDIO;
    CHECK(rpr_ecosystem_provider_register(&registry, &provider) == REAPER_ECOSYSTEM_CAPABILITY_DENIED, "foreign capabilities cannot be registered under another owner");

    provider.capabilities = REAPER_ECOSYSTEM_CAP_HOPE_YOU_RISE;
    provider.allowed_effects = REAPER_ECOSYSTEM_EFFECT_ALL << 8U;
    CHECK(rpr_ecosystem_provider_register(&registry, &provider) == REAPER_ECOSYSTEM_INVALID_ARGUMENT, "unknown effect bits are rejected");
}

int main(void) {
    test_inventory();
    test_register_and_dispatch();
    test_fail_closed_routing_and_effects();
    test_limits_and_provider_failures();
    test_descriptor_validation();

    if (failures != 0) {
        (void)fprintf(stderr, "%d ecosystem provider test(s) failed\n", failures);
        return 1;
    }
    (void)puts("REAPER_ECOSYSTEM_PROVIDER_V1:PASS");
    return 0;
}
