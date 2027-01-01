# Architecture

```text
.ril source
   |
   v
Lexer/parser (line-oriented grammar)
   |
   v
Typed instruction model
   |
   v
Validator (symbol table, types, block targets, terminators)
   |
   v
LLVM IR emitter
   |
   v
Clang / LLVM backend
   |-------------------|
   v                   v
object (.o/.obj)    executable
   |
   v
Reaper native linker / loader integration
```

## Design choices

- **No physical-register API.** RIL expresses typed operations and explicit memory access; LLVM handles allocation, instruction selection and ABI details.
- **No mandatory RIL runtime.** The language has no garbage collector, hidden scheduler or runtime startup requirement. Ordinary external ABI calls provide the initial system boundary.
- **Small compiler core.** Parser, validator and code generator are independent modules. The compiler emits textual LLVM IR, which is easy to inspect and test.
- **Host integration by stable CLI.** Reaper's Python and C layers do not depend on internal compiler classes. The adapters can be replaced without changing the source language.
- **Target selection is explicit.** The target triple is embedded in LLVM IR and also passed to Clang. A cross target still requires an installed Clang backend and compatible linker/sysroot.

## Safety model

RIL is a systems language, not a memory-safe language. Pointer arithmetic and raw loads/stores are intentionally explicit. v0.1 catches type mismatches and malformed control flow but cannot prove pointer validity, data-race freedom, or memory lifetime correctness.
