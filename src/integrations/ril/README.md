# Reaper Instruction Language (RIL)

**RIL 0.1.0** — optional low-level instruction-language toolchain for Reaper projects. It targets the gap between high-level `.rpr` programs and hand-written assembler: fixed-width integer operations, branches, pointers, explicit memory and function calls. RIL is a separate optional integration package, not a second canonical Reaper grammar or an alternate compiler frontend.

RIL source (`.ril`) is validated and translated to LLVM IR; Clang/LLVM performs native code generation and honours the selected ABI. This separates its low-level source semantics from physical register allocation and architecture-specific instruction selection.

> This archive is an independent working MVP, not a claim to replace every x86/ARM assembler feature. Privileged instructions, boot sectors, interrupt handlers, SIMD intrinsics and linker scripts remain outside v0.1.

## Features in 0.1

- fixed-width integer types `i1`, `i8`, `i16`, `i32`, `i64`, `i128`;
- `ptr` values and parameters;
- arithmetic, bitwise operations, comparisons and casts;
- explicit stack memory with `alloca`, `load`, `store` and `gep`;
- basic blocks, branches, returns and external ABI calls;
- LLVM IR, object-file and executable output;
- Python host adapter and C ABI bridge sources for future Reaper build integration.

## Requirements

- Python 3.10 or newer;
- LLVM/Clang with LLVM IR support;
- CMake 3.16+ only when building the optional C bridge.

## Standalone use

From this directory:

```bash
python -m pip install .
rilc --help
rilc check examples/add.ril
rilc build examples/add.ril --emit exe -o build/add
```

To emit an object file or LLVM IR:

```bash
rilc build examples/add.ril --emit obj -o build/add.o
rilc build examples/add.ril --emit llvm -o build/add.ll
```

## Reaper integration boundary

This package is deliberately installed under `integrations/ril/`. Its `.ril` files, parser, validator and LLVM backend remain RIL-owned. Reaper does not automatically route `.ril` through its canonical `.rpr` parser, nor does this package register a second compiler/runtime in the main CLI. `integration/reaper/` contains a no-shell Python CLI adapter and an optional C ABI bridge; adoption into a Reaper build graph requires a separate reviewed contract and CI qualification.

RIL is not memory-safe: explicit pointer arithmetic and loads/stores are permitted. Version 0.1 checks types and control-flow structure but does not prove pointer validity, lifetime safety or data-race freedom.

## Tests

```bash
python -m unittest discover -s tests -v
```

The tests cover parsing, type validation, generated native code, memory operations, external C ABI calls and rejection of invalid input. Native execution tests require a working LLVM/Clang toolchain.

## License

MIT. See [LICENSE](LICENSE).
