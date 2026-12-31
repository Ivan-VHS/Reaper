#ifndef IVHS_REAPER_ZIG_H
#define IVHS_REAPER_ZIG_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ABI v1 status codes: 0 success, 1 null output, 2 integer overflow. */
uint32_t ivhs_reaper_zig_abi_version(void);
uint8_t ivhs_reaper_size_add(size_t left, size_t right, size_t *out);

#ifdef __cplusplus
}
#endif

#endif
