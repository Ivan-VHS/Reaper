#include "reaper/crc32c.h"

uint32_t reaper_crc32c_update(uint32_t crc, const void *data, size_t length)
{
    const unsigned char *bytes = (const unsigned char *)data;
    if (length > 0u && data == NULL) return crc;
    for (size_t index = 0u; index < length; ++index) {
        crc ^= (uint32_t)bytes[index];
        for (unsigned bit = 0u; bit < 8u; ++bit) {
            const uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1u) ^ (UINT32_C(0x82f63b78) & mask);
        }
    }
    return crc;
}

uint32_t reaper_crc32c(const void *data, size_t length)
{
    if (length > 0u && data == NULL) return 0u;
    return reaper_crc32c_update(UINT32_MAX, data, length) ^ UINT32_MAX;
}
