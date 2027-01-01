#include "reaper/ecosystem_provider.h"

#include <string.h>

static int32_t fixture_invoke(
    void *context,
    const ReaperEcosystemRequestV1 *request,
    ReaperEcosystemResponseV1 *response
) {
    (void)context;
    if (request == NULL || response == NULL ||
        (request->input_bytes > 0U &&
         (request->input == NULL || response->output == NULL)) ||
        request->input_bytes > response->output_capacity) {
        return 1;
    }
    if (request->input_bytes > 0U) {
        (void)memcpy(response->output, request->input, request->input_bytes);
    }
    response->output_bytes = request->input_bytes;
    return 0;
}

#if defined(_WIN32)
#define REAPER_FIXTURE_EXPORT __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
#define REAPER_FIXTURE_EXPORT __attribute__((visibility("default")))
#else
#define REAPER_FIXTURE_EXPORT
#endif

REAPER_FIXTURE_EXPORT ReaperEcosystemStatus rpr_test_kaskad_provider_v1(
    void *host_context,
    ReaperEcosystemProviderDescriptorV1 *out_descriptor
) {
    if (out_descriptor == NULL) return REAPER_ECOSYSTEM_INVALID_ARGUMENT;
    memset(out_descriptor, 0, sizeof(*out_descriptor));
    out_descriptor->abi_version = REAPER_ECOSYSTEM_PROVIDER_ABI_VERSION;
    out_descriptor->struct_size = (uint32_t)sizeof(*out_descriptor);
    out_descriptor->repository_id = "kaskad";
    out_descriptor->capabilities = REAPER_ECOSYSTEM_CAP_KASKAD_RESEARCH;
    out_descriptor->allowed_effects = 0U;
    out_descriptor->max_request_bytes = 64U;
    out_descriptor->max_response_bytes = 64U;
    out_descriptor->invoke = fixture_invoke;
    out_descriptor->provider_context = host_context;
    return REAPER_ECOSYSTEM_OK;
}
