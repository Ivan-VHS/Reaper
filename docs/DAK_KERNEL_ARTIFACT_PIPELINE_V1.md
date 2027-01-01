# Reaper DAK kernel artifact pipeline v1

**Status:** implemented static-image packaging and loader-plan validation slice. This is not a claim that the Reaper source language can yet compile the complete DAK kernel or start Mora.

## Purpose

This module closes one concrete gap between Reaper's DABI64 object output and DAK's kernel-image toolchain:

`.rpr source → verified LIR → DABI64 assembly → DAK-marked ET_REL → static ET_EXEC → validated ELF load plan`

The source compiler remains a bounded scalar subset. The new artifact layer does not silently widen that subset or execute privileged instructions.

## Implemented contract

- Every input must be little-endian ELF64, x86-64, ET_REL, and carry `EI_OSABI=0xD5`.
- Every object must contain exactly one `.note.dak.abi` SHT_NOTE with the exact DAK name, DABI64 version, x86-64 target identifier and flags.
- The existing static ELF linker resolves symbols and applies the supported x86-64 relocations. Undefined strong symbols and writable-executable sections remain rejected.
- The final ET_EXEC receives a DAK `PT_NOTE` and the DAK OSABI marker.
- The result is passed through the existing ELF loader planner. Entry-in-executable-segment, segment bounds, overlap, alignment and W^X rules must pass before the artifact is returned.
- Object count is bounded at 256. The DAK note header must fit in the header load segment's reserved first page; oversize program-header tables fail closed.

## API

`include/reaper/dak_kernel_artifact.h` exposes:

- `reaper_dak_kernel_image_build`: validate objects, statically link, attach the note and verify the load plan.
- `reaper_dak_kernel_image_verify`: validate an existing DAK ET_EXEC artifact.
- `reaper_dak_kernel_image_destroy`: release the owned output buffer.

The builder never maps memory, transfers control, enables interrupts, invokes Limine, or starts a desktop session.

## Build and test

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-dak-kernel-artifact-tests --parallel
ctest --test-dir build --output-on-failure -R native-dak-kernel-artifact
```

Tests cover a successful ET_REL-to-ET_EXEC build, DAK ABI-note validation, incompatible ABI versions, missing notes, W^X rejection and linked-image identity validation.

## Remaining gates before a loaded DAK desktop

This artifact pipeline is an enabling compiler/toolchain slice, not a bootable kernel. The next required Reaper/DAK milestones remain:

1. Native Reaper lowering for the kernel's actual fixed-width records, pointers, slices, ownership, atomics, MMIO, interrupts and boot protocol entry contract.
2. A Reaper-authored Limine entry/startup module and a freestanding runtime with zero hosted symbols.
3. Reaper-owned construction and verification of the boot image/initramfs, pinned to the DAK boot contract.
4. QEMU BIOS/UEFI tests that prove kernel entry, memory initialization, scheduler, IPC and service startup.
5. A real DABI64 user process and display/compositor services that start Mora, followed by a captured desktop session tied to the exact image hash and commit.

Until these pass, describe this feature as **DAK ET_EXEC artifact pipeline verified**, not **DAK kernel booted** or **desktop running**.
