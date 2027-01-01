# Native compiler

See [Backend compatibility](BACKEND_COMPATIBILITY.md) for the current Interpreter / VM / C17 matrix and the distinction between source acceptance, IR representation and generated machine code.: complete front end and DAK scalar backend

## Reaper-authored host C17 compiler command

The Reaper-authored CFG compiler is available through the package CLI:

~~~sh
reaper compile examples/native_target_runtime_smoke.rpr --emit-c build/program.c
reaper compile examples/native_target_runtime_smoke.rpr --native build/program
~~~

This command invokes selfhost/compiler.rpr in the Reaper reference runtime. The host-side Python module only parses command-line options, runs the source compiler with bounded runtime limits, and publishes completed artifacts atomically. Reaper retains source analysis, Typed AST, CFG/IR verification, optimization and C17 emission. Generated C17 imports include/reaper/compiler_runtime.h and links src/compiler_runtime.c for checked i64 arithmetic, floor division/remainder, and bounded i64-to-text formatting.

This is a working host-executable route for the compiler.rpr scalar/control-flow subset. It is not the DABI64 LIR compiler path below, does not emit DAK ELF objects, and does not establish whole-language parity or a self-hosted bootstrap. Unsupported source forms fail with the compiler's structured diagnostic instead of silently falling back to another backend.
## Native text conversion slice

The checked C17 AOT backend now executes the canonical `examples/hello.rpr`
program. Its hosted text subset supports `text(i64)`, `text(bool)`, and
identity conversion for an existing string. Integer formatting goes through
the bounded C17 runtime helper `rpr_format_i64`; generated executables link
`src/compiler_runtime.c` and include `include/reaper/compiler_runtime.h`.
The native parity suite compares the hello program's ordered output with both
the reference runtime and bytecode VM.

This is a deliberately narrow qualification, not general `Display` support:
other value types and the remaining six backend-parity scenarios continue to
fail closed with source-located diagnostics until their own runtime contracts
and tests are implemented.

## Native UTF-8 string predicates

The hosted C17 subset now lowers `contains(text, text)`, `starts_with(text, text)`,
and `ends_with(text, text)` to pure, verified Native IR runtime calls. The
implementations compare exact UTF-8 byte sequences without allocating memory;
for valid UTF-8 strings this preserves substring, prefix, suffix and empty-needle
semantics. The native overload of `contains` is deliberately text-only; map and
sequence membership remain reference-runtime operations until their own typed
native contracts are implemented.

## Implemented source path

The C17 compiler now has a connected whole-program path for a deliberately bounded scalar subset:

~~~text
.rpr source
  -> UTF-8-aware lexer
  -> expression and statement parser
  -> owned program AST
  -> HIR name, scope, mutability and type checks
  -> MIR functions and control-flow graph
  -> LIR virtual registers and local stack slots
  -> DAK DABI64 v1 GNU assembly
  -> ELF64 relocatable object with DAK ABI identity
~~~

The AST accepts declarations, immutable and mutable bindings, reassignment, craft functions and parameters, blocks, yield/emit, when/otherwise, loop while, each, lists, calls, indexes and the :: pipeline. HIR resolves names and checks lexical scopes, mutability, function arity and basic types. MIR builds function and control-flow representations. LIR assigns virtual registers, parameter maps and local slots.

## First end-to-end DABI64 machine-code subset

The current full-program target compiles:

- signed i64 parameters, locals and return values;
- make, vary and change;
- direct craft calls with checked argument count and tagged i64 values;
- checked signed +, -, *, / operations;
- when/otherwise branches;
- loop while back edges;
- :: pipe calls, with the left value inserted as argument zero.

A full source program is compiled with:

~~~sh
./build/reaper-c --emit-asm --target dak-dabi64-v1 \
    examples/native/program.rpr -o build/program.s
~~~

A separate end-to-end test assembles and links the result with a test caller. It executes the top-level program and generated craft functions, including nested calls, local variables, the pipeline operator, conditional branches, a while loop, arithmetic overflow and division-by-zero propagation.

The following constructs are parsed and represented by earlier IR stages but are deliberately rejected by the current machine-code backend: emit, each, list/index operations, dynamic calls, captures, strings and collection built-ins. They require a real DAK I/O, string and collection runtime. Parsing or LIR representation is not claimed as executable support.

## DAK DABI64 v1 contract

DABI64 is a custom x86-64 DAK calling convention, not System V.

| Register / property | Contract |
|---|---|
| R10 | pointer to a read-only DAKCallFrame |
| R11 | pointer to a writable DAKCallResult |
| RAX | DAKAbiStatus return value |
| RSP | 32-byte aligned by the caller immediately before CALL |
| Frame/result/argument addresses | 16-byte aligned |

The frame is 48 bytes and carries the magic, major/minor ABI version, byte size, argument count, capture count, flags, reserved fields and argument/capture pointers. DAKValue and DAKCallResult are 16 bytes. V1 supports up to 64 scalar i64 arguments, no captures and zero flags. A generated function writes a typed result only on success.

The ABI header and host-side reference validator live in the separate DAK repository:
[DAK DABI64 header](https://github.com/Ivan-VHS/DAK/blob/feat/dabi64-abi-runtime/include/dak/abi/dabi64.h) · [DABI64 contract](https://github.com/Ivan-VHS/DAK/blob/feat/dabi64-abi-runtime/docs/abi/DABI64.md).

## Produce a DAK-marked ELF object

The compiler emits assembly. The host assembler currently creates the relocatable object; the finalizer verifies ELF64/x86-64, checks for the .note.DAK.abi section and sets the DAK EI_OSABI marker (0xD5):

~~~sh
python scripts/dak_assemble.py \
    --cc cc \
    --assembly build/program.s \
    --object build/program.o
~~~

This produces an ELF64 ET_REL object carrying a DAK OSABI marker and ABI note. It is not a native ELF object writer or static linker. Relocation policy, linker scripts, kernel loading and executable startup still need to be implemented.

## Native C17 memory policy

The native C17 build rejects variable-length automatic arrays. On GCC, Clang and AppleClang, `-Wvla -Werror=vla` is applied at directory scope so project targets and native test targets inherit the same rule. A CTest negative probe compiles a deliberately invalid fixture and requires the compiler to reject it with the VLA diagnostic.

Use a compile-time-sized array when its bound is part of the contract. When storage size is known only at runtime, use an explicit bounded allocator/arena or a separately owned heap allocation with a checked size and lifetime. Do not make stack consumption depend on untrusted or runtime input.

This is a native build policy, not a change to the Reaper source-language grammar or ABI. Compilers outside the GNU/Clang family do not receive unsupported warning flags; their existing C17 mode remains in force.

## Build and test

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
~~~

The test suite includes program AST parsing, HIR checks, MIR CFG verification, LIR register/slot verification, deterministic assembly, whole-program DABI64 execution and ELF object finalization.

The next compiler milestones are typed collection lowering, explicit runtime-call contracts, ownership and deterministic drop, a versioned canonical native IR, and a direct object/ELF backend. Each remains separate from this first AOT slice until its conformance tests pass.


## Native IR scalar extension — checked u32

The C17 IR verifier, executor and optimizer now share a distinct u32 subset: bounded constants, typed add/subtract/multiply/divide, and explicit failure for overflow, underflow and division by zero. Native signed `div.i64` also uses the language's floor-based sign convention, including negative operands, through one shared checked helper. The optimizer also folds checked `neg.i64` and the complete checked u32 arithmetic subset; invalid constant operations remain diagnostics rather than wrapped values. This is a lower-level IR primitive, not a new source-language feature.

The current .rpr parser, Python Canonical IR/VM and C17 AOT lowering do not yet emit or execute source-level u32 operations. The AOT compiler remains the limited scalar subset documented above; no direct ELF writer, DABI64 backend or freestanding runtime is implied. The next gate is to connect the type through the source AST, canonical IR and AOT lowering with differential boundary tests.

## Fixed-width scalar bindings — experimental subset

The parser accepts typed scalar declarations such as `make count: u32 := 42` and `vary index: u8 := 0`. The supported integer widths are `i8/u8`, `i16/u16`, `i32/u32` and `i64/u64`.

The fixed-width contract now travels through the source AST, Canonical IR declaration metadata, static typechecker, reference tree-walk runtime and bytecode VM. Runtime values retain their width, so arithmetic results are checked even when they are emitted directly instead of being assigned back to a variable. Compile-time integer literals are accepted only when they fit the declared width; a literal next to a fixed-width operand may be contextually converted only after the same range check.

The scalar C17 AOT backend lowers the same annotated bindings to fixed-width C types. Unsigned arithmetic checks overflow, underflow, division by zero and exponentiation at each step. Narrow signed arithmetic checks its declared minimum/maximum before returning a value. Generated C includes source `#line` directives, while Canonical IR and the VM retain explicit source-map entries.

**Current boundary:** this is scalar binding and expression support. Function parameters and return types remain the existing integer subset; records/struct layout, bounded aggregate types, ownership/borrow checking, regions, ABI lowering for aggregates, freestanding startup/runtime, target-specific object writing and direct ELF emission are not part of this change. Host AOT still uses the installed C compiler and linker.


## Canonical Typed IR host C17 backend — checked u32 scalar subset

The isolated Canonical Typed IR v1 host C17 emitter now accepts these additional value operations:

- `const.u32` with an immediate in the inclusive `0..UINT32_MAX` range;
- `add.u32`, `sub.u32`, `mul.u32` and `div.u32`, each requiring two earlier values of the same `u32` type;
- `copy` for values of the same verified scalar type.

The verifier rejects out-of-range constants, wrong operand types, missing or forward operands, and values outside the backend's declared scalar subset. Generated C17 checks addition overflow, subtraction underflow, multiplication overflow and division by zero before producing a result. The existing checked i64 operations remain supported.

The dedicated `native-typed-ir-u32-c17-backend` test compares generated output with a checked-in golden fixture, executes the generated fixture through the host C test harness, and exercises the checked helpers at overflow, underflow and divide-by-zero boundaries.

**Boundary:** this remains a deliberately narrow backend slice: one parameter-free function, one basic block, and an i64 or u32 return. The test harness transports the u32 result through its existing `int64_t *` result carrier; this does not define a public Reaper function ABI. The emitter produces C17 source for a host compiler, not machine code or an object file. It does not add source-level `u32` expressions to the canonical `.rpr` parser, general CFG/phi lowering, MMIO, inline assembly, interrupt handling, privileged execution or physical device access.


## Backend structural markers — specified, not yet executable

[Backend Structural Markers v1](BACKEND_STRUCTURAL_MARKERS_V1.md) defines three future source-level contracts that will affect native lowering:

- `-` binds a logical function to a registered target-specific implementation. The native compiler must resolve the target, verify signature/effect/ownership/ABI parity and reject duplicate or missing bindings before emission.
- `:` introduces a typed aggregate or named cluster. Lowering requires verified element/field types, size arithmetic, alignment, field offsets, ownership and lifetime. Runtime-sized storage must use an explicit bounded allocator/arena; it must not lower to a variable-length automatic array.
- `--` introduces a statically resolved class-composition stack. Lowering requires compatible layouts, deterministic composition order and a verified dispatch table; dynamic class injection is not implied.

All three remain `specified`. They are not accepted by the current reference parser or the native C17 compiler, and they do not extend the currently implemented AOT subset. The native backend must not infer executable support from this design document or from token recognition alone.


## Windows x64 executable builds

The C17 AOT path can now create a real Windows x64 console executable from the supported Reaper source subset. Use the explicit target so the compiler selects a Windows toolchain and verifies the resulting binary instead of trusting the filename:

~~~sh
python -m reaper build examples/native_target_runtime_smoke.rpr \
    --target windows-x64 \
    --output build/native-target-smoke.exe
~~~

The default cross-compiler is `x86_64-w64-mingw32-gcc`. Set `REAPER_WINDOWS_CC` or pass `--cc` to select another GCC/Clang-compatible MinGW-w64 driver. On Ubuntu/Debian, install the `gcc-mingw-w64-x86-64` package. The linker receives static MinGW runtime flags so the produced console executable does not depend on separate MinGW runtime DLLs.

The shorter `reaper build source.rpr` command builds for the host and chooses the usual host executable suffix. `reaper build source.rpr --target windows-x64` defaults to `source.exe`. The existing `source.rpr --native output.exe --target windows-x64` form remains available.

Before publishing the output, Reaper verifies the DOS `MZ` signature, PE signature, AMD64 machine identifier (`0x8664`), PE32+ optional-header magic (`0x20B`), executable-image flag and section-table bounds. An ELF/Mach-O file merely named `.exe` is rejected. The target is a Windows x86-64 console PE32+ executable; it is not a GUI-subsystem binary.

**Implementation boundary:** Reaper still emits the checked C17 AOT subset for this route. MinGW-w64 performs machine-code generation, COFF/PE emission, CRT integration and linking. This does not claim that Reaper's planned direct PE/COFF writer, general-purpose native backend, complete language parity or self-hosted Windows ABI lowering is implemented. Unsupported source constructs continue to fail closed.

## Shared checked i64 runtime

Generated C17 arithmetic now delegates signed addition, subtraction, multiplication, floor division, remainder and unary negation to the checked helpers in `src/compiler_runtime.c`. The helper API publishes results only on success, rejects division by zero and signed overflow (including negation of `INT64_MIN`), and is covered by both direct C runtime tests and generated-executable regressions.
