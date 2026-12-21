# Embedded C workbench

Reference MCU profiles, FLASH/SRAM budgets and starter templates remain advisory. A Linux UIO physical MMIO backend is now available for peripherals exported by a reviewed UIO kernel driver; the native fake-bus API remains available for tests. This does not add MCU probe programming, firmware flashing, bootloader writes, interrupts or DMA. Verify the vendor memory map and driver configuration before accessing hardware.


## Processor/kernel control model

The repository also contains an executable Reaper reference-runtime contract for core lifecycle, wrap-safe timing, pressure response, cooperative quotas, bounded tracing, memory-range checks and verified update staging. It is a deterministic policy model, not a privileged scheduler or hardware backend. See [PROCESSOR_KERNEL_MODEL_V1.md](PROCESSOR_KERNEL_MODEL_V1.md).

## Reaper hardware contract

The native core now exposes a checked MMIO descriptor and host-adapter API in include/reaper/hardware.h. It validates region bounds, register width, alignment, access mode, capabilities and read/write ordering before calling a supplied platform adapter. It does not itself map physical addresses or access a device. Existing MCU profiles and generated linker scripts remain advisory until a specific board, vendor memory map, toolchain and hardware-in-the-loop test are qualified. See [HARDWARE_LANGUAGE.md](HARDWARE_LANGUAGE.md).

## Reaper-native Hardware Workspace v1

The versioned, executable Reaper contract is in `selfhost/hardware_workspace.rpr`; its schema, exact data shapes and trust boundaries are documented in [HARDWARE_WORKSPACE_V1.md](HARDWARE_WORKSPACE_V1.md). It validates target triples and ABI metadata, typed peripheral/register manifests, non-overlapping Flash/SRAM/ROM/MMIO/reserved/DMA maps, linker-section placement, stack/heap/static/IRQ/DMA budgets, typed inspection-IR projections, simulator argv plans, captured register/memory snapshots, and per-project authorization preflight. The contract suite runs as `python -m unittest tests.test_hardware_workspace -v`.

This remains a policy/validation layer: it does not run a compiler, launch QEMU, connect a probe, map physical addresses, flash firmware, or enforce privileged OS/driver authorization.


## Linux UIO physical backend

On Linux, include/reaper/hardware_uio.h and src/hardware_uio.c implement a real UIO-backed MMIO transport for reviewed UIO_MEM_PHYS drivers. The backend checks the character-device major/minor identity, requires expected_base = sysfs addr + offset, limits expected_size to size - offset, maps only the pages intersecting the grant, and rejects writes unless REAPER_HW_CAP_MMIO_WRITE is explicitly granted and the process can open the node writable. The sysfs ABI does not expose map memory type, so audit the selected driver's registration before use. No /dev/mem fallback. See [Linux UIO physical MMIO backend](LINUX_UIO_HARDWARE_BACKEND.md). Hosted CI uses a file-backed mapping, not a physical board.
