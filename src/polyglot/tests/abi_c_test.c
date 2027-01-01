#include "vhs_polyglot.h"

#include <stddef.h>
#include <stdio.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        (void)fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        return 1; \
    } \
} while (0)

int main(void)
{
    const char module_id[] = "vhs.polyglot.c-smoke";
    const char module_version[] = "1.0.0";
    vhs_polyglot_module_v1 module = {
        VHS_POLYGLOT_ABI_VERSION,
        (uint32_t)sizeof(vhs_polyglot_module_v1),
        module_id,
        module_version,
        UINT64_C(0)
    };

    CHECK(vhs_polyglot_abi_version() == VHS_POLYGLOT_ABI_VERSION);
    CHECK(vhs_polyglot_validate_module_v1(&module) == VHS_POLYGLOT_OK);
    CHECK(vhs_polyglot_validate_module_v1(NULL) == VHS_POLYGLOT_E_NULL_ARGUMENT);

    module.abi_version = VHS_POLYGLOT_ABI_VERSION + 1u;
    CHECK(vhs_polyglot_validate_module_v1(&module) == VHS_POLYGLOT_E_ABI_MISMATCH);
    module.abi_version = VHS_POLYGLOT_ABI_VERSION;

    module.struct_size = (uint32_t)offsetof(vhs_polyglot_module_v1, capabilities);
    CHECK(vhs_polyglot_validate_module_v1(&module) == VHS_POLYGLOT_E_STRUCT_TOO_SMALL);
    module.struct_size = (uint32_t)sizeof(vhs_polyglot_module_v1);

    module.module_id_utf8 = "";
    CHECK(vhs_polyglot_validate_module_v1(&module) == VHS_POLYGLOT_E_EMPTY_MODULE_ID);
    module.module_id_utf8 = module_id;
    module.module_version_utf8 = "";
    CHECK(vhs_polyglot_validate_module_v1(&module) == VHS_POLYGLOT_E_EMPTY_MODULE_VERSION);

    CHECK(vhs_polyglot_status_name(VHS_POLYGLOT_OK)[0] == 'o');
    CHECK(vhs_polyglot_status_name((vhs_polyglot_status)999)[0] == 'u');
    return 0;
}
