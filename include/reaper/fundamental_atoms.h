#ifndef REAPER_FUNDAMENTAL_ATOMS_H
#define REAPER_FUNDAMENTAL_ATOMS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_FA_ATOM_COUNT 136u

/* Checked operations return 0 on success and -1 on invalid arguments.
 * UTF-8 validation returns 1 for valid input, 0 for malformed input,
 * and -1 when its pointer/length pair is invalid. */
int reaper_fa_mask_u64(unsigned offset, unsigned width, uint64_t *mask);
int reaper_fa_extract_u64(uint64_t value, unsigned offset, unsigned width,
                          uint64_t *result);
int reaper_fa_rotate_left_u64(uint64_t value, unsigned amount, unsigned width,
                              uint64_t *result);
unsigned reaper_fa_popcount_u64(uint64_t value);
unsigned reaper_fa_clz_u64(uint64_t value);
unsigned reaper_fa_ctz_u64(uint64_t value);
int reaper_fa_bswap(uint64_t value, unsigned byte_count, uint64_t *result);
int reaper_fa_utf8_validate(const uint8_t *data, size_t length);
int reaper_fa_decode_vlq(const uint8_t *data, size_t length,
                          uint64_t *value, size_t *consumed);

#ifdef __cplusplus
}
#endif

#endif
