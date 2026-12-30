#include "reaper/fundamental_atoms.h"

#include <assert.h>
#include <stdint.h>

int main(void)
{
    uint64_t value = 0u;
    size_t consumed = 0u;
    const uint8_t valid_utf8[] = {0xf0u, 0x9fu, 0x8eu, 0x80u};
    const uint8_t invalid_utf8[] = {0xc0u, 0x80u};
    const uint8_t vlq[] = {0x81u, 0x00u};

    assert(reaper_fa_mask_u64(8u, 8u, &value) == 0);
    assert(value == UINT64_C(0xff00));
    assert(reaper_fa_extract_u64(UINT64_C(0x1234), 8u, 8u, &value) == 0);
    assert(value == UINT64_C(0x12));
    assert(reaper_fa_rotate_left_u64(UINT64_C(0x81), 1u, 8u, &value) == 0);
    assert(value == UINT64_C(0x03));
    assert(reaper_fa_popcount_u64(UINT64_C(0xf0f0)) == 8u);
    assert(reaper_fa_clz_u64(0u) == 64u);
    assert(reaper_fa_ctz_u64(0u) == 64u);
    assert(reaper_fa_bswap(UINT64_C(0x12345678), 4u, &value) == 0);
    assert(value == UINT64_C(0x78563412));
    assert(reaper_fa_utf8_validate(valid_utf8, sizeof(valid_utf8)) == 1);
    assert(reaper_fa_utf8_validate(invalid_utf8, sizeof(invalid_utf8)) == 0);
    assert(reaper_fa_decode_vlq(vlq, sizeof(vlq), &value, &consumed) == 0);
    assert(value == UINT64_C(128) && consumed == 2u);
    assert(reaper_fa_mask_u64(63u, 2u, &value) == -1);
    assert(reaper_fa_decode_vlq(vlq, 1u, &value, &consumed) == -1);
    return 0;
}
