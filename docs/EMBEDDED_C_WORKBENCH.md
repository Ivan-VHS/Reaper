# Embedded C workbench

Reference MCU profiles, FLASH/SRAM budgets and starter templates are advisory. MMIO is simulated only. No firmware, bootloader, physical register or device is flashed or written. Verify vendor documentation before hardware use.


## Processor/kernel control model

The repository also contains an executable Reaper reference-runtime contract for core lifecycle, wrap-safe timing, pressure response, cooperative quotas, bounded tracing, memory-range checks and verified update staging. It is a deterministic policy model, not a privileged scheduler or hardware backend. See [PROCESSOR_KERNEL_MODEL_V1.md](PROCESSOR_KERNEL_MODEL_V1.md).

## Reaper hardware contract

The native core now exposes a checked MMIO descriptor and host-adapter API in include/reaper/hardware.h. It validates region bounds, register width, alignment, access mode, capabilities and read/write ordering before calling a supplied platform adapter. It does not itself map physical addresses or access a device. Existing MCU profiles and generated linker scripts remain advisory until a specific board, vendor memory map, toolchain and hardware-in-the-loop test are qualified. See [HARDWARE_LANGUAGE.md](HARDWARE_LANGUAGE.md).

## Reaper-native Hardware Workspace v1

The versioned, executable Reaper contract is in `selfhost/hardware_workspace.rpr`; its schema, exact data shapes and trust boundaries are documented in [HARDWARE_WORKSPACE_V1.md](HARDWARE_WORKSPACE_V1.md). It validates target triples and ABI metadata, typed peripheral/register manifests, non-overlapping Flash/SRAM/ROM/MMIO/reserved/DMA maps, linker-section placement, stack/heap/static/IRQ/DMA budgets, typed inspection-IR projections, simulator argv plans, captured register/memory snapshots, and per-project authorization preflight. The contract suite runs as `python -m unittest tests.test_hardware_workspace -v`.

This remains a policy/validation layer: it does not run a compiler, launch QEMU, connect a probe, map physical addresses, flash firmware, or enforce privileged OS/driver authorization.
