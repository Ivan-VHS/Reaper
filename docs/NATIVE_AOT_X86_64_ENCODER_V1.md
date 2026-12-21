# Reaper Native AOT — x86-64 machine encoder v1

**Contract:** `native-aot.x86_64.encoder.v1`  
**Implementation:** Reaper source, `selfhost/native_aot_x86_64.rpr`  
**Conformance:** `selfhost/native_aot_x86_64_tests.rpr`  
**Status:** implemented instruction encoder slice; not a complete executable backend.

## Scope

This increment adds a deterministic x86-64 long-mode instruction encoder written in Reaper. It returns raw instruction bytes and does not invoke an assembler, compiler driver or shell process.

Supported forms:

- `ret`, `nop`, `syscall`;
- `push r64`, `pop r64`;
- `mov r64, imm64`;
- register-to-register `mov`, `add`, `sub`, `imul`, `cmp`, `test`;
- RBP-relative `mov` loads and stores with signed disp32;
- `call rel32`, `jmp rel32`, `je rel32`, `jne rel32`.

The public register numbering is stable: RAX=0, RCX=1, RDX=2, RBX=3, RSP=4, RBP=5, RSI=6, RDI=7, and R8..R15=8..15. REX and ModRM generation is explicit and tested with extended registers.

## Safety and determinism

Every encoder validates register IDs, immediate width, signed displacement range and instruction selector before returning bytes. Errors use stable `RPR-AOT-X64-xxxx` codes. Little-endian encoding is implemented with Reaper integer arithmetic; negative values are emitted as two's-complement byte sequences.

Unknown opcodes fail closed. The module produces byte arrays only; it does not claim that arbitrary LIR can be encoded.

## Remaining integration gates

1. Implement target-neutral machine LIR with explicit blocks, terminators, values, calls, effects and source maps.
2. Add liveness analysis, linear-scan register allocation, callee-saved register handling, spill slots and stack-frame layout.
3. Connect verified Reaper LIR to this encoder, including branch labels and relocation records; do not use text assembly as an intermediate representation.
4. Connect encoded sections and symbols to the existing native ELF64 writer and static linker, then add ELF note and startup metadata for DAK DABI64.
5. Implement equivalent PE/COFF object serialization and Windows x64 ABI lowering; do not label a Linux ELF image as a Windows executable.
6. Complete runtime-call lowering, ownership/drop insertion and source-language parity before advertising strings, collections, I/O, modules or dynamic dispatch as native.
7. Add AArch64, RISC-V and E2K backends as separately qualified targets; architecture catalogue entries are not backend evidence.
8. Prove stage-0/stage-1/stage-2 self-host builds and compare normalized compiler artifacts.
9. Run differential, negative, fuzz, resource-limit, ABI, object/linker and native execution tests on actual target runners.

The encoder is one implemented building block, not a claim that the complete Reaper AOT pipeline or Python retirement gate has passed.
