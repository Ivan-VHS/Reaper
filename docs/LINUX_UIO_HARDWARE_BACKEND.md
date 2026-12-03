# Linux UIO physical MMIO backend

**Status:** Linux UIO transport implemented; hardware-in-the-loop qualification is board-specific and not claimed by repository CI.  
**Native API:** include/reaper/hardware_uio.h  
**Implementation:** src/hardware_uio.c  
**Tests:** tests/test_hardware_uio.c

## What this backend does

The Linux backend connects the existing checked ReaperHwBus descriptor API to a memory region exported by a Linux UIO character device. It performs real volatile 8-, 16-, 32- and (on 64-bit hosts) 64-bit MMIO loads/stores through the UIO mapping.

Before mapping, it verifies all of the following:

- the path is exactly /dev/uioN, not an arbitrary file or /dev/mem;
- the opened object is a character device;
- its major:minor identity matches /sys/class/uio/uioN/dev;
- the selected UIO map has a page-aligned address and page-multiple size;
- the project's expected_base equals sysfs addr + offset;
- the granted byte count fits within sysfs size - offset;
- only the pages intersecting the granted range are mapped;
- the resulting map is at most 64 MiB;
- the caller provides an explicit non-zero capability mask.

Each access is checked again against the selected physical base and size. The bus adapter also independently checks the read/write capability. Endian conversion is performed at the width requested by the register descriptor. Ordered accesses use CPU I/O barriers on x86_64, ARMv7+/AArch64 and RISC-V. On other Linux architectures, only relaxed access ordering is accepted; acquire/release/seq-cst requests fail closed.

The backend consumes the existing ReaperHwRegion and ReaperHwRegister contracts. Width, alignment, register access mode, required capability bits and read/write memory-order validation remain enforced by reaper_hw_read / reaper_hw_write before the physical callback executes.

## Build

Linux only:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure -R 'native-hardware(-uio)?'
```

The UIO test suite uses an unlinked temporary file as a memory-backed device. It exercises actual mmap access, byte order, width, ordering, read-only capability enforcement, map bounds and rejection of unapproved device paths. It does not open or write a physical device in CI.

## Device setup

A platform-specific kernel driver must first register the device as UIO and expose a map under /sys/class/uio/uioN/maps/mapM. The driver owns the safe physical resource reservation and the map's memory attributes. The host administrator must then grant the intended process access to /dev/uioN using the platform's normal device-permission mechanism (for example a narrowly scoped udev rule).

Inspect the identity and map metadata before creating the Reaper project grant:

```sh
cat /sys/class/uio/uio0/name
cat /sys/class/uio/uio0/dev
cat /sys/class/uio/uio0/maps/map0/addr
cat /sys/class/uio/uio0/maps/map0/size
cat /sys/class/uio/uio0/maps/map0/offset
stat -c '%F %t:%T %n' /dev/uio0
```

Do not grant broad access to every UIO node. Grant only the node and map belonging to the intended peripheral, and use a read-only device-node permission where inspection is sufficient.

## Native C usage

The example below intentionally grants read capability only. The expected base and size must come from a reviewed board manifest and must match the selected UIO driver's sysfs map.

```c
#include "reaper/hardware.h"
#include "reaper/hardware_uio.h"

#include <stdint.h>
#include <stdio.h>

int main(void) {
    ReaperHwUioConfig config = {
        .device_path = "/dev/uio0",
        .map_index = 0,
        .expected_base = UINT64_C(0x48000000),
        .expected_size = UINT64_C(0x1000),
        .granted_capabilities = REAPER_HW_CAP_MMIO_READ
    };
    ReaperHwUio *uio = NULL;
    ReaperHwBus bus = {0};
    ReaperHwRegion region = {0};
    ReaperHwRegister id = {
        .name = "DEVICE_ID",
        .offset = 0x00,
        .width_bits = 32,
        .access = REAPER_HW_ACCESS_READ_ONLY,
        .endian = REAPER_HW_ENDIAN_LITTLE,
        .required_capabilities = 0
    };
    ReaperHwError error = {0};
    uint64_t value = 0;

    if (reaper_hw_uio_open(&config, &uio, &error) != REAPER_HW_OK) {
        fprintf(stderr, "UIO open failed: %s\n", error.message);
        return 1;
    }
    if (reaper_hw_uio_get_region(uio, &region, &error) != REAPER_HW_OK ||
        reaper_hw_uio_get_bus(uio, &bus, &error) != REAPER_HW_OK ||
        reaper_hw_read(&bus, &region, &id, config.granted_capabilities,
                       REAPER_HW_ORDER_ACQUIRE, &value, &error) != REAPER_HW_OK) {
        fprintf(stderr, "MMIO read failed: %s\n", error.message);
        reaper_hw_uio_close(uio);
        return 1;
    }

    printf("DEVICE_ID = 0x%08llx\n", (unsigned long long)value);
    reaper_hw_uio_close(uio);
    return 0;
}
```

To enable writes, the host must opt in by including REAPER_HW_CAP_MMIO_WRITE in the grant and the process must have write permission to the selected UIO node. This is deliberately not the default. The register descriptor must independently permit the write. W1C/W1S writes are sent directly as the caller-supplied mask; the backend never performs an implicit read-modify-write.

## Trust boundary and limits

- The UIO sysfs ABI does not expose the kernel map's uio_mem.memtype. Audit the selected driver and use this physical transport only when it registers the map as UIO_MEM_PHYS. Standard uio_pci_generic and uio_pdrv_genirq drivers use UIO_MEM_PHYS; a custom UIO_MEM_LOGICAL/ UIO_MEM_VIRTUAL map is not a physical MMIO transport.
- Linux UIO and the kernel driver are the mapping/physical-resource boundary. The Reaper library does not elevate privileges.
- The granted_capabilities field is a host-supplied grant, not a cryptographic project identity or an authorization broker. The OS device-node permissions remain the effective process boundary. A future broker must validate the project manifest and persist the audit record before granting a writable UIO descriptor.
- /dev/mem, arbitrary physical-address mappings, kernel module loading, board flashing and bootloader writes are not implemented.
- This backend does not enumerate MCU debug probes, speak CMSIS-DAP/J-Link/ST-Link, execute SWD/JTAG transactions, manage interrupts or allocate/synchronize DMA buffers.
- UIO memory attributes and hardware barriers still depend on the selected kernel driver and CPU/platform. A board is not qualified merely because the UIO map opens.
- CI uses a file-backed mapping test; no physical board is attached to hosted runners.

The first supported physical transport is therefore **Linux UIO-backed MMIO for devices whose reviewed kernel driver exposes a UIO map**. MCU probe and firmware-programming support require separate transports and their own authorization/qualification gates.
