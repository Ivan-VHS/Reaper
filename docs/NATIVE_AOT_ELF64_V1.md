# Reaper Native AOT — static ELF64 image writer v1

**Contract:** `native-aot.elf64.static-image.v1`  
**Implementation:** `selfhost/native_aot_elf64.rpr`  
**Conformance:** `selfhost/native_aot_elf64_tests.rpr`

## Implemented end-to-end image stage

The Reaper-authored writer consumes `NATIVE_CODE_ARTIFACT_V1` from the straight-line x86-64 LIR backend and emits a complete byte-array artifact for a static Linux x86-64 ELF64 `ET_EXEC`. It does not invoke GNU as, GCC, Clang, LLVM lld, or the existing C17 object writer/linker.

The image contains:

- an ELF64 little-endian `ET_EXEC` header;
- one page-aligned `PT_LOAD` segment at virtual address `0x400000`, read/execute only;
- a Reaper-authored `_start` stub at file offset `0x1000`;
- the generated `_reaper_entry` immediately after the 34-byte startup stub;
- no `PT_INTERP`, dynamic section, external relocations, section table or writable-executable segment.

The startup stub calls the generated function, checks its status in RDX, and exits through Linux x86-64 `syscall 60`. On success it exits with the low byte of RAX; on checked arithmetic overflow it exits with status 1. The emitted image preserves the machine-code source map.

## Deliberate v1 limits

This is a single-function, no-argument, no-relocation executable image. It is not a general ELF linker. It accepts only the `LINUX_X86_64` target and `REAPER_X64_STATUS_RDX_VALUE_RAX_V1` entry ABI. The code body supports only the straight-line i64 operation subset emitted by `native_aot_x86_64_lir.rpr`.

It does not yet support object archives, multiple source objects, external symbol resolution, branches/calls within generated program code, dynamic libraries, TLS, unwind metadata, debug sections, BSS, writable data, user arguments, filesystem/network runtime, strings, collections or effectful host operations. The image is emitted as a byte array; a Reaper-owned CLI/file sink and an actual Linux execute test are separate acceptance requirements.

## Acceptance

```sh
python -m reaper selfhost/native_aot_x86_64_tests.rpr
python -m reaper selfhost/native_aot_x86_64_lir_tests.rpr
python -m reaper selfhost/native_aot_elf64_tests.rpr
```

These are Reaper source conformance tests executed by the current compatibility host. They validate ELF field layouts and startup bytes, not yet kernel execution of the generated image.
