# Reaper self-hosted execution kernel v1

**Status:** historical v1 slice; superseded by the expanded experimental execution-kernel v2. See [SELFHOST_EXECUTION_KERNEL_V2.md](SELFHOST_EXECUTION_KERNEL_V2.md).  
**Entrypoint:** `selfhost/execution_kernel.rpr`  
**Input contract:** verified `reaper.ir.v1` from `selfhost/compiler.rpr`.

## Pipeline

```text
source
  -> lexer_core.rpr
  -> program_parser_core.rpr
  -> Typed AST v1
  -> compiler.rpr semantic analysis and CFG lowering
  -> ir_core.rpr verifier
  -> optimizer
  -> reaper.ir.v1
       -> vm_core.rpr + runtime_core.rpr
       -> native_backend_core.rpr
```

The new language statements `break` and `continue` now have keyword tokens, parser productions, Typed AST kinds, loop-context semantic validation, and CFG lowering. `break` transfers to the current loop's exit block; `continue` transfers to its condition block. Nested loops use a lexical target stack. Both statements fail with `RPR-E3112` outside a loop.

## Reaper-authored runtime and VM

`runtime_core.rpr` owns checked signed-i64 arithmetic, floor division/modulo, comparisons and condition truth. It returns explicit success/error records for overflow, division by zero and unsupported operators.

`vm_core.rpr` first validates the complete input module with `ir_core.rpr`. It then interprets basic blocks and their terminators with bounded instruction and output budgets. SSA temporaries and allocated memory slots are maintained in separate tables. Observable `emit` values are returned in order in the VM result record. The VM is written in Reaper; it does not call the Python bytecode VM.

## Reaper-authored native backend

`native_backend_core.rpr` lowers the same verified IR into GNU assembler text for **x86-64 System V ELF**. It emits stack-frame slots, checked arithmetic sequences, comparisons, branches, jumps and `printf` output. The native artifact is assembly source, not an object file: an external assembler/linker is still required, for example:

```sh
cc generated.s -o generated
./generated
```

This increment does not claim Windows x64, DAK DABI64, AArch64, direct ELF writing, relocations, register allocation, function calls, aggregate/text output or complete language parity. Unsupported native opcodes/types return explicit errors.

## Running the fixture

From the repository root, execute `selfhost/execution_kernel_tests.rpr` through the current Reaper bootstrap runner. The fixture checks:
- lex/parse/semantic/CFG integration for nested `when`, `break` and `continue`;
- VM result and floor arithmetic;
- native assembly artifact generation;
- rejection of loop-control statements outside loops;
- fail-closed native text emission.

The pipeline uses the existing bootstrap's half-open code-point spans. Canonical UTF-8 byte offsets and UTF-16 editor projections remain separate migration work.
