# Reaper RV32I assembler v1

The processor assembler provides two entry points:

- `reaper_rv32_assemble` encodes a bounded typed instruction array.
- `reaper_rv32_assemble_source` parses a bounded RV32I assembly text buffer,
  lowers supported pseudo-operations and emits the same versioned object ABI.

## Source profile

The current source frontend accepts the `.text` section, `.section .text`,
`.globl` / `.global`, labels, integer registers (`x0`–`x31`) and standard
ABI register aliases. It supports RV32I base integer instructions: immediate
and register arithmetic/logical operations, shifts, loads/stores, six branch
conditions, `jal`, `jalr`, `lui`, `auipc`, `fence`, `fence.i` (Zifencei), `ecall` and `ebreak`.

Pseudo-operations currently lowered are `nop`, `mv`, `li`, `j`, `call`,
`ret`, `jr`, `beqz` and `bnez`. `li` is expanded to one or two base
instructions as needed. Branch and jump labels create PC-relative relocations.

## Deliberate boundaries

- Maximum source size: 64 KiB; maximum line length: 512 bytes.
- Maximum instruction, label and relocation counts are bounded by the RV32
  object ABI.
- Only a single executable `.text` section is represented by the current ABI.
- All defined labels are exported; local binding and external undefined symbols
  are not representable yet.
- `.data`, `.bss`, alignment, arbitrary expressions, macros, includes,
  floating-point, compressed, vector and privileged extension instruction sets
  are not part of this source profile.
- This is an RV32I source assembler and flat-object producer, not a claim of a
  complete GNU as/NASM replacement or a multi-ISA assembler.

Diagnostics use stable `RASM-E###` codes and one-based line/column locations.
The emulator implements the same integer, branch, load/store and fence subset.
ECALL and EBREAK are bounded simulator stop events; no host syscall is invoked.
The linker remains a separate stage and resolves only relocation kinds present
in the current RV32I object ABI.
