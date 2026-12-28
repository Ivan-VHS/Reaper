#include "reaper/crc32c.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    static const char vector[] = "123456789";
    uint32_t crc = UINT32_MAX;
    assert(reaper_crc32c(vector, sizeof vector - 1u) == UINT32_C(0xe3069283));
    crc = reaper_crc32c_update(crc, vector, 4u);
    crc = reaper_crc32c_update(crc, vector + 4u, sizeof vector - 1u - 4u);
    assert((crc ^ UINT32_MAX) == UINT32_C(0xe3069283));
    assert(reaper_crc32c(NULL, 0u) == 0u);
    assert(reaper_crc32c(NULL, 1u) == 0u);
    puts("native CRC32C tests passed");
    return 0;
}
