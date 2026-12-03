#ifndef REAPER_HARDWARE_UIO_H
#define REAPER_HARDWARE_UIO_H

#include "reaper/hardware.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(__linux__)

/*
 * Linux UIO-backed physical MMIO transport.
 *
 * Access is restricted to one named /dev/uioN device and one map whose
 * physical base is verified against sysfs. The caller must separately obtain
 * OS device-node permissions and pass an explicit capability grant.
 *
 * The default grant is read-only. No /dev/mem fallback is provided.
 */
typedef struct ReaperHwUio ReaperHwUio;

typedef struct {
    const char *device_path;       /* Exactly /dev/uioN */
    uint32_t map_index;
    uint64_t expected_base;        /* Must match sysfs mapN/addr + mapN/offset */
    uint64_t expected_size;        /* Non-zero, <= sysfs mapN/size - mapN/offset */
    uint32_t granted_capabilities; /* READ by default; WRITE must be explicit */
} ReaperHwUioConfig;

ReaperHwStatus reaper_hw_uio_open(
    const ReaperHwUioConfig *config,
    ReaperHwUio **out_uio,
    ReaperHwError *error
);

ReaperHwStatus reaper_hw_uio_get_region(
    const ReaperHwUio *uio,
    ReaperHwRegion *region,
    ReaperHwError *error
);

ReaperHwStatus reaper_hw_uio_get_bus(
    ReaperHwUio *uio,
    ReaperHwBus *bus,
    ReaperHwError *error
);

void reaper_hw_uio_close(ReaperHwUio *uio);

#ifdef REAPER_HW_UIO_TESTING
/* Test-only anonymous-file attachment. Never exported by the production library. */
ReaperHwStatus reaper_hw_uio_test_bind(
    int backing_fd,
    uint64_t physical_base,
    size_t region_size,
    size_t page_offset,
    uint32_t granted_capabilities,
    ReaperHwUio **out_uio,
    ReaperHwError *error
);
#endif

#endif /* __linux__ */

#ifdef __cplusplus
}
#endif

#endif
