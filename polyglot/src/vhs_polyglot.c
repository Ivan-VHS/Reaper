#include "vhs_polyglot.h"

uint32_t vhs_polyglot_abi_version(void)
{
    return VHS_POLYGLOT_ABI_VERSION;
}

vhs_polyglot_status
vhs_polyglot_validate_module_v1(const vhs_polyglot_module_v1 *module)
{
    if (module == 0) {
        return VHS_POLYGLOT_E_NULL_ARGUMENT;
    }
    if (module->struct_size < (uint32_t)sizeof(vhs_polyglot_module_v1)) {
        return VHS_POLYGLOT_E_STRUCT_TOO_SMALL;
    }
    if (module->abi_version != VHS_POLYGLOT_ABI_VERSION) {
        return VHS_POLYGLOT_E_ABI_MISMATCH;
    }
    if (module->module_id_utf8 == 0 || module->module_id_utf8[0] == '\0') {
        return VHS_POLYGLOT_E_EMPTY_MODULE_ID;
    }
    if (module->module_version_utf8 == 0 || module->module_version_utf8[0] == '\0') {
        return VHS_POLYGLOT_E_EMPTY_MODULE_VERSION;
    }
    return VHS_POLYGLOT_OK;
}

const char *vhs_polyglot_status_name(vhs_polyglot_status status)
{
    switch (status) {
    case VHS_POLYGLOT_OK: return "ok";
    case VHS_POLYGLOT_E_NULL_ARGUMENT: return "null_argument";
    case VHS_POLYGLOT_E_ABI_MISMATCH: return "abi_mismatch";
    case VHS_POLYGLOT_E_STRUCT_TOO_SMALL: return "struct_too_small";
    case VHS_POLYGLOT_E_EMPTY_MODULE_ID: return "empty_module_id";
    case VHS_POLYGLOT_E_EMPTY_MODULE_VERSION: return "empty_module_version";
    default: return "unknown_status";
    }
}
