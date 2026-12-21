#ifndef REAPER_IVHS_INSTALLER_HOST_H
#define REAPER_IVHS_INSTALLER_HOST_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define REAPER_IVHS_HOST_ABI_VERSION UINT32_C(1)

typedef enum ReaperIvhsHostStatus {
    REAPER_IVHS_HOST_OK = 0,
    REAPER_IVHS_HOST_INVALID_ARGUMENT = 1
} ReaperIvhsHostStatus;

typedef struct ReaperIvhsHostV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    char os[24];
    char arch[24];
    char target[64];
    uint16_t pointer_bits;
    char endianness[8];
    uint8_t supported;
    uint8_t reserved[5];
} ReaperIvhsHostV1;

/* Detect compile-time host ABI facts; unknown OS/ISA values are not supported. */
ReaperIvhsHostStatus reaper_ivhs_host_detect_v1(ReaperIvhsHostV1 *out_host);

#ifdef __cplusplus
}
#endif

#endif
