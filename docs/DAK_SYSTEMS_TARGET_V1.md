# Reaper → DAK systems target v1

Status: **integration smoke slice; not a complete systems-language backend**.

This profile binds the existing Reaper native DABI64 scalar backend to DAK's
versioned systems ABI checks. It deliberately keeps ownership boundaries
clear: Reaper owns language semantics and code generation; DAK owns kernel
syscall numbers, memory policy, module admission and privilege enforcement.

## What is executable today

`targets/dak/systems_abi_v1.rpr` is valid input for the currently supported
native scalar program path. It exercises typed HIR/MIR/LIR construction,
local slots, direct function calls, integer arithmetic and conditional control
flow. The native DAK backend accepts an explicitly constrained scalar subset
and rejects values / operations outside it.

The verified build path is:

```text
.rpr source
  → native lexer / program parser
  → typed HIR
  → control-flow MIR
  → verified LIR
  → DABI64 x86-64 assembly
  → host assembler
  → ELF64 ET_REL + DAK ABI note
```

`reaper-c --emit-asm --target dak-dabi64-v1` emits assembly. The repository's
`scripts/dak_assemble.py` invokes a host assembler and validates ELF class,
endianness, ET_REL, x86-64 machine, `.note.dak.abi`, then marks `EI_OSABI=0xD5`.
This is an assembler bridge, not yet a freestanding compiler-owned object
writer for the full Reaper language.

The DAK kernel artifact pipeline now accepts DAK-marked ET_REL objects carrying
a versioned `.note.dak.abi`, links the bounded static image through Reaper's
ELF64 linker, adds a DAK `PT_NOTE`, and verifies the resulting ET_EXEC with the
ELF loader's load-plan checks (including entry coverage and W^X). This proves
object-to-image packaging for the accepted subset only; it does not create a
Limine handoff entry, compile the complete kernel, or boot DAK.

## DAK systems ABI bridge

The DAK-side `native/reaper/include/dak/reaper/systems_v1.h` contract provides
an independent, C11-checked module boundary for:

- fixed-width scalar kinds, pointer/slice/array descriptors, explicit struct
  fields and enum discriminants;
- record-layout validation (field bounds, alignment, overlap, duplicate IDs,
  unresolved field types and by-value recursive struct rejection);
- memory-region descriptors with address-space, kind, permissions, ownership
  generation and W^X checks;
- bounded request validation for the current x86-64 syscall table.

The validator checks metadata shape. It does **not** prove that an arbitrary
address is mapped, readable or writable. Actual page-table and user-copy
validation stays in the kernel path.

## ABI separation is mandatory

Two contracts must not be conflated:

1. **Reaper DABI64 function entry**: R10 points to the call frame, R11 to the
   result, RAX returns status; this is used for native Reaper module entries.
2. **Current DAK x86-64 syscall trap**: `int $0x80`; RAX is the syscall number
   and the argument registers are RDI, RSI, RDX, R10, R8 and R9. DAK's kernel
   entry/dispatcher owns this contract.

The smoke module does not emit a syscall instruction or gain kernel privilege.
System-call invocation remains a DAK-owned runtime / kernel adapter operation.

## Explicitly not qualified by v1

The native source compiler does not yet lower user-declared `struct`, `enum`,
`ptr<T>`, `slice<T>`, imports/modules, ownership/borrow regions, drops,
atomics, MMIO, DMA, interrupt handlers or a `syscall` intrinsic to machine
code. DAK's layout descriptors are ABI metadata and a validator, not evidence
that these constructs are implemented in the Reaper source language.

The `native-dak-systems-elf` smoke test itself still stops at a marked
relocatable object; it does not load that object or execute it in kernel mode.
Separately, `reaper_dak_kernel_image_build` now links an explicitly supplied
bounded object set into a standalone DAK ET_EXEC and verifies its load plan.
Neither path currently compiles the complete DAK kernel or supplies a Limine
entry protocol. Kernel boot integration still requires the real Reaper kernel
modules, freestanding runtime closure, native boot handoff, privilege and
capability enforcement, and QEMU BIOS/UEFI evidence.

## Acceptance command

The Reaper CMake test `native-dak-systems-elf` compiles the smoke `.rpr` with
`reaper-c`, assembles it through `dak_assemble.py`, and verifies the resulting
ELF64 ET_REL target marker and ABI note. DAK's `dak-reaper-systems-abi-v1`
C test validates the independent type-layout, memory-region and syscall
request contracts.
