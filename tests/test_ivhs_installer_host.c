#ifdef NDEBUG
#undef NDEBUG
#endif
#include "reaper/ivhs_installer_host.h"

#include <assert.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    ReaperIvhsHostV1 host;

    assert(reaper_ivhs_host_detect_v1(NULL) == REAPER_IVHS_HOST_INVALID_ARGUMENT);
    memset(&host, 0xA5, sizeof(host));
    assert(reaper_ivhs_host_detect_v1(&host) == REAPER_IVHS_HOST_OK);

    assert(host.abi_version == REAPER_IVHS_HOST_ABI_VERSION);
    assert(host.struct_size == (uint32_t)sizeof(host));
    assert(host.os[0] != '\0');
    assert(host.arch[0] != '\0');
    assert(host.target[0] != '\0');
    assert(host.pointer_bits == (uint16_t)(sizeof(void *) * CHAR_BIT));
    assert(strcmp(host.endianness, "little") == 0 ||
           strcmp(host.endianness, "big") == 0);
    assert(host.supported <= 1u);

    {
        char expected[64];
        int written = snprintf(expected, sizeof(expected), "%s-%s", host.os, host.arch);
        assert(written > 0);
        assert((size_t)written < sizeof(expected));
        assert(strcmp(host.target, expected) == 0);
    }

    puts("IVHS host-profile tests passed");
    return 0;
}
