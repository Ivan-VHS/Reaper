# Direct Typed IR to x86-64 ELF64 backend v1

**Status:** implementation added on feat/native-typed-ir-x86-64-elf; requires CI and review before merge.  
**Input:** verified Canonical Typed IR v1 (ReaperTypedIrModule).  
**Output:** deterministic x86-64 ELF64 relocatable object (ET_REL).  
**Current qualified profile:** x86_64-unknown-linux-gnu, little-endian, 64-bit pointers, System V AMD64 entry adapter.

## Purpose

This increment closes one real integration gap: the existing Typed IR host backend emits C17 source, while the repository's ELF64 writer previously had no direct Typed IR machine-code producer.

The new C17 backend in:

- include/reaper/native_x86_64_backend.h
- src/native_x86_64_backend.c

consumes a verified Typed IR v1 module, emits x86-64 instructions directly into a bounded .text buffer, and passes that section to the existing reaper_elf64_write_object implementation.

No C compiler or assembler is invoked by this backend.

## Qualified source/IR subset

The first vertical slice intentionally supports exactly:

- one function;
- no function parameters;
- one basic block;
- a RETURN terminator;
- i64 and u32 value/result types;
- const.i64, add.i64, sub.i64, mul.i64;
- const.u32, add.u32, sub.u32, mul.u32, div.u32;
- copy.

The emitted object exports reaper_native_entry with the C-facing signature:

~~~c
int32_t reaper_native_entry(uint64_t *result);
~~~

The entry returns zero on success and a non-zero status for checked arithmetic failure. The result pointer is written only after successful evaluation. Signed i64 add/subtract/multiply detect overflow; u32 add/subtract/multiply detect range errors; u32 division rejects a zero divisor.

Every input is verified by reaper_typed_ir_verify before lowering. A target mismatch, invalid Typed IR, unsupported signature, CFG shape, type or opcode returns a stable backend error and no object bytes.

## Architecture

~~~text
Canonical Typed IR v1
  -> Typed IR verifier
  -> target/ABI/shape gate
  -> verified x86-64 Machine IR v1
  -> x86-64 SysV instruction encoder
  -> bounded stack-slot layout
  -> checked arithmetic failure edges
  -> ELF64 ET_REL writer
  -> object bytes
~~~

The native backend is connected in root CMakeLists.txt as:

- reaper_elf64_writer — existing ELF64 writer, now a reusable static target;
- reaper_native_x86_64_backend — verified Typed IR to x86-64 Machine IR v1 to machine-code emitter;
- reaper-native-x86-64-backend-tests — focused positive/negative object tests.

## Explicit exclusions

This is not yet a complete Reaper compiler or whole-source AOT route. It does not yet implement:

- source parser/semantic frontend integration with this direct emitter;
- multi-function objects, parameters, calls or external symbol relocations from Typed IR;
- multiple blocks, branch lowering, dominance, block arguments or phi resolution;
- machine LIR, liveness analysis, physical register allocation or spilling;
- general stack-frame/aggregate ABI classification;
- text, bool, f32/f64, pointer, aggregate, collection or generic value codegen;
- DWARF/unwind metadata, TLS, PIC/PIE, GOT/PLT, dynamic linking or shared libraries;
- AArch64, E2K or DAK DABI64 machine-code output from this SysV emitter;
- execution/loading of emitted objects.

The repository's existing DABI64 LIR-to-assembly backend remains a separate target-specific path. DABI64 is not SysV AMD64 and must not be selected by this emitter.

**Separate end-to-end consumer:** `reaper_native_compile_expression_elf64` now adapts the existing native expression frontend and verified HIR/MIR/LIR to Canonical Typed IR v1, invokes this backend, emits a startup object, resolves relocations with the in-tree ELF64 linker and produces a runnable static ELF64 ET_EXEC for a bounded signed-i64 expression profile. See [REAPER_NATIVE_AOT_TO_EXECUTABLE_V1.md](REAPER_NATIVE_AOT_TO_EXECUTABLE_V1.md). This consumer does not expand the standalone backend's IR subset or make the whole language native.

## Verification

The focused test target and Linux execution harness check:

1. direct Typed IR to ELF64 ET_REL generation;
2. ELF magic, class, endianness, type and machine fields;
3. deterministic byte-for-byte output;
4. signed and unsigned arithmetic lowering paths;
5. target mismatch, malformed IR and unsupported function shape rejection;\n6. host-linking and execution of emitted objects for successful i64/u32 values, i64 overflow, u32 division by zero and null-result rejection.

Build and run:

~~~sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-native-x86-64-backend-tests --parallel
ctest --test-dir build -R "native-x86-64-(typed-ir-elf64|generated-code-execution)" --output-on-failure
~~~

A passing focused run establishes hosted linking and execution only for the four tested scalar fixtures. It does not establish general linker compatibility, executable loading for other runtime profiles, native source-language coverage, DAK ABI compatibility or full backend parity. Those require separate end-to-end tests.
