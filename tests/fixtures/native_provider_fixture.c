#include "reaper/provider_sdk_v1.h"

#include <stdint.h>

static ReaperTypedStatus fixture_add(
    void *context,
    const ReaperTypedValue *arguments,
    size_t count,
    ReaperTypedValue *result
) {
    (void)context;
    if (arguments == NULL || result == NULL || count != 2U)
        return REAPER_TYPED_INVALID_ARGUMENT;
    result->kind = REAPER_TYPED_I64;
    result->flags = 0U;
    result->as.i64 = arguments[0].as.i64 + arguments[1].as.i64;
    return REAPER_TYPED_OK;
}

int32_t reaper_provider_register_v1(const ReaperProviderHostV1 *host) {
    static const ReaperTypedArgumentSpec arguments[] = {
        {.kind = REAPER_TYPED_I64},
        {.kind = REAPER_TYPED_I64}
    };
    static const ReaperTypedOperationSpec operation = {
        .domain = "math",
        .name = "add",
        .abi_major = 1U,
        .abi_minor = 0U,
        .required_capabilities = 0U,
        .arguments = arguments,
        .argument_count = 2U,
        .result = {.kind = REAPER_TYPED_I64},
        .handler = fixture_add,
        .context = NULL
    };
    static const ReaperProviderExportV1 provider_export = {
        .struct_size = (uint32_t)sizeof(ReaperProviderExportV1),
        .contract_suffix = "math.add",
        .domain = "math",
        .name = "add",
        .abi_major = 1U,
        .abi_minor = 0U,
        .effects = 0U,
        .operation = &operation
    };
    if (host == NULL || host->struct_size < (uint32_t)sizeof(*host) ||
        host->abi_version != REAPER_PROVIDER_SDK_ABI_VERSION ||
        host->identity == NULL || host->register_export == NULL)
        return REAPER_PROVIDER_SDK_ABI_MISMATCH;
    return host->register_export(host->context, &provider_export);
}
