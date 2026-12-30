# Reaper Native Systems Toolchain v1

**Status:** experimental integration increment over the Reaper self-hosted execution-kernel v2.  
**Language owner:** Reaper.  
**Native target currently linked:** Linux x86-64, System V ABI, ELF.  
**Intermediate:** verified `reaper.ir.v1`; the native backend emits GNU assembler directly.  
**Host orchestration:** Python CLI adapter; language semantics and code emission remain in `.rpr` modules.

## Purpose

This toolchain gives Reaper a direct native build route for systems and application programs. It does not translate Reaper source into C. The path is:

```text
.rpr source
  -> Reaper lexer/parser
  -> semantic and control-flow checks
  -> verified reaper.ir.v1
  -> Reaper-authored x86-64 System V assembly
  -> host assembler/linker
  -> ELF executable
```

The Python adapter locates the Reaper-authored modules, invokes the normal Reaper runtime with bounded resources, checks the artifact envelope, writes files atomically and runs the host assembler/linker. It does not parse the language, infer types, lower IR or generate machine instructions.

## Commands

From a Reaper checkout:

```sh
python -m pip install -e .

# Compile Reaper source directly to an ELF executable.
reaper native build examples/native_systems/recursive_sum.rpr -o build/recursive_sum

# Emit the exact GNU assembly without linking.
reaper native emit-asm examples/native_systems/recursive_sum.rpr -o build/recursive_sum.s

# Machine-readable build summary.
reaper native build examples/native_systems/recursive_sum.rpr --json
```

The standalone entry point is `reaper-native build ...` or `reaper-native emit-asm ...` when installed by the package metadata.

## Supported source subset

This route reuses the existing experimental execution-kernel v2 contract. The current native emitter supports the tested subset of:

- signed i64 and boolean scalar values;
- immutable/mutable bindings and checked reassignment;
- arithmetic and comparisons with explicit overflow/division failure paths;
- `craft` functions with direct, statically resolved calls, recursion, at most six i64 parameters and i64 return values;
- `when` / `otherwise`, `loop while`, `break` and `continue`;
- `each` over homogeneous fixed `Array<i64>` literals;
- `match` over i64/bool scalar literals;
- lexical `defer` blocks with deterministic LIFO cleanup;
- integer/boolean `emit` through the host C library's `printf` entry point.

The supported syntax is the intersection of the canonical Reaper frontend, semantic analysis, verified IR, and this backend. Parsing a feature elsewhere in Reaper does not imply that this native target accepts it.

## Explicit limits

This is a working native path for a bounded systems-language slice, not yet a drop-in replacement for all of C, C++, Rust, Zig or Go. The following are not claimed by v1:

- full Reaper language parity or a stable language ABI;
- pointers, reference/borrow checking, aggregates/struct layout, generics, closures or dynamic dispatch;
- general strings/collections, arbitrary iterators, exceptions or stack unwinding;
- threads, atomics, async, FFI, inline assembly, MMIO, DMA, IRQ or privileged execution;
- target-independent LIR, register allocation, direct ELF/COFF/Mach-O object writing, relocations, static linking or a loader;
- Windows, macOS, AArch64, RISC-V, DAK DABI64 or freestanding targets;
- a C-free runtime: the current emitter calls `printf` and `exit` from the host C library, and the system toolchain performs assembly and linking.

Unsupported source operations return a structured native diagnostic before an executable is published. They do not fall back to the C17 transpiler or the Python VM.

## Toolchain requirements

Executable linking is currently qualified only on Linux x86-64 with a GCC/Clang-compatible `cc`, `clang` or `gcc` driver and the platform's normal assembler, linker and C runtime. `emit-asm` can export the System V assembly on other hosts, but the resulting binary is not portable to another ABI.

## Integration points

- `selfhost/native_systems_toolchain.rpr` is the Reaper-authored facade.
- `reaper/native_systems.py` is the bounded host adapter and CLI.
- `reaper/cli.py` exposes `reaper native ...`.
- `pyproject.toml` installs the Reaper-authored compiler, VM, runtime, native backend and facade together.
- `tests/test_native_systems_toolchain.py` checks direct assembly, native execution, artifact identity and fail-closed diagnostics.

## Promotion gates

Before this route is advertised as production-ready, CI must pass the native conformance suite on a clean Linux x86-64 checkout, then expand target support behind versioned contracts. The next engineering gates are: typed aggregate layout and ABI classification; explicit ownership/borrow/drop semantics; standard-library and runtime contracts; native debug/source maps; direct ELF object writer and relocations; broader backend parity; deterministic bootstrap; and a Reaper 0 → Reaper 1 → Reaper 2 rebuild agreement.
