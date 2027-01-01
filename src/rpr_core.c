#include "reaper/rpr_core.h"

RprCoreStatus rpr_core_query_info(RprCoreInfo *out_info)
{
    if (out_info == NULL) {
        return RPR_CORE_INVALID_ARGUMENT;
    }

    *out_info = (RprCoreInfo){
        .abi_version = RPR_CORE_ABI_VERSION,
        .struct_size = (uint32_t)sizeof(*out_info),
        .capabilities =
            RPR_CORE_CAP_BOUNDED_MEMORY_ARENAS |
            RPR_CORE_CAP_TYPED_IR_V1_VERIFY |
            RPR_CORE_CAP_TYPED_IR_V2_VERIFY |
            RPR_CORE_CAP_NATIVE_EXPRESSION_EMISSION |
            RPR_CORE_CAP_SINGLE_FACADE_ENTRYPOINT
    };
    return RPR_CORE_OK;
}
