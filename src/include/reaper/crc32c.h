#ifndef REAPER_CRC32C_H
#define REAPER_CRC32C_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Update an unfinished CRC32C accumulator (normally initialized to UINT32_MAX). */
uint32_t reaper_crc32c_update(uint32_t crc, const void *data, size_t length);

/* Return the finalized Castagnoli CRC32C. NULL is valid only for length zero. */
uint32_t reaper_crc32c(const void *data, size_t length);

#ifdef __cplusplus
}
#endif
#endif
