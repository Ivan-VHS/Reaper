# Reaper DAK kernel artifact pipeline v1

**Status:** implemented static-image packaging and loader-plan validation slice. This is not a claim that the Reaper source language can yet compile the complete DAK kernel or start Mora.

## Purpose

This module closes one concrete gap between Reaper's DABI64 object output and DAK's kernel-image toolchain:

`.rpr source → verified LIR → DABI64 assembly → DAK-marked ET_REL → static ET_EXEC → validated ELF load plan`

The source compiler remains a bounded scalar subset. The new artifact layer does not silently widen that subset or execute privileged instructions.

## Implemented contract

- Every input must be little-endian ELF64, x86-64, ET_REL, and carry `EI_OSABI=0xD5`.
- Every object must contain exactly one `.note.dak.abi` SHT_NOTE with the exact DAK name, DABI64 version, x86-64 target identifier and flags.
- Allocatable input note sections are treated as metadata by the generic static linker and are not mapped into PT_LOAD; the DAK image layer emits one canonical read-only PT_NOTE.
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

## Command-line delivery tool

CMake builds `reaper-dak-kernel-image`, a bounded command-line frontend over
the same artifact API. It reads DAK-marked ET_REL object files, validates the
complete input set, links the image, and publishes the output through a
temporary file followed by rename. Each input is limited to 64 MiB, the total
input set to 512 MiB, and object count to 256.

```sh
reaper-dak-kernel-image build --entry _start --output build/dak/kernel.elf build/boot.o build/kernel.o
reaper-dak-kernel-image verify build/dak/kernel.elf
```

The verify command reports the ELF entry and PT_LOAD count only after the DAK
ABI note and loader plan have passed. It does not load the image into memory
or execute it.

CMake also builds `reaper-dak-elf-mark-osabi`. This native validator checks
ELF64 class/endianness, x86-64 machine, ET_REL/ET_EXEC type, the unique
32-byte `.note.dak.abi` section and (for ET_EXEC) its PT_NOTE segment before
setting `EI_OSABI=0xD5`. The CLI round-trip CTest exercises it on both the
fixture object and the final linked image.


## Build and test

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-elf64-linker-tests reaper-elf64-limine-linker-tests reaper-dak-kernel-artifact-tests reaper-dak-kernel-image reaper-dak-elf-mark-osabi --parallel
ctest --test-dir build --output-on-failure -R 'native-(elf64-linker|elf64-limine-linker|dak-kernel-(artifact|image-help|image-roundtrip))'
```

Tests cover a successful ET_REL-to-ET_EXEC build, allocatable assembler-style DAK ABI notes, incompatible ABI versions, missing notes, W^X rejection and linked-image identity validation. The CLI round-trip test writes a fixture ET_REL object, builds the image through the executable, and verifies the on-disk result.

## Reaper freestanding x86-64 target slice

The native Reaper CLI exposes `reaper-freestanding-x86_64-v1`. It emits a
SysV-callable `reaper_kernel_stage0` adapter around the verified scalar
DABI64 program entry. The adapter builds the fixed 48-byte DABI64 call frame,
calls the generated `dak_fn_1` stage-zero function directly, verifies both
the DABI64 status and its zero-valued `i64` result, and returns a bounded
status to a C kernel caller.
It uses only the stack and direct calls; it does not import libc, allocate
memory, or perform implicit host I/O.

The current acceptance fixture is
`targets/dak/freestanding_stage0.rpr`. CTest compiles that source through
the native Reaper frontend, assembles the emitted source into an ELF64 object,
and inspects undefined symbols. This proves one bounded freestanding Reaper
module can be produced; it does not claim that the whole DAK kernel is written
in Reaper or that pointers, records, MMIO, interrupts and the complete runtime
are supported by the language backend.

## Remaining gates before a loaded DAK desktop

This artifact pipeline is an enabling compiler/toolchain slice, not a bootable kernel. The next required Reaper/DAK milestones remain:

1. Native Reaper lowering for the kernel's actual fixed-width records, pointers, slices, ownership, atomics, MMIO, interrupts and boot protocol entry contract.
2. A Reaper-authored Limine entry/startup module and a freestanding runtime with zero hosted symbols.
3. Reaper-owned construction and verification of the boot image/initramfs, pinned to the DAK boot contract.
4. QEMU BIOS/UEFI tests that prove kernel entry, memory initialization, scheduler, IPC and service startup.
5. Integrate `reaper_elf64_link_limine` with the actual DAK kernel
   link inputs, synthesize the linker-script boundary symbols
   (`__kernel_start/end`, text/rodata/data bounds and request range bounds),
   then prove program-header parity against DAK's existing LLD kernel image.
   The new Limine profile is separately tested, but DAK's production boot
   workflow still links its kernel with the pinned LLD script.
6. A real DABI64 user process and display/compositor services that start Mora,
   followed by a captured desktop session tied to the exact image hash and commit.

Until these pass, describe this feature as **DAK ET_EXEC artifact pipeline verified**, not **DAK kernel booted** or **desktop running**.
