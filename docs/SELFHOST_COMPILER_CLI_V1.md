# Reaper self-host compiler: C17 runtime and CLI

**Status:** implementation increment; native host CFG subset only.  
**Owner:** Reaper language/toolchain.  
**Native runtime owner:** Reaper C17 compiler runtime.

## User-facing build route

Compile a supported scalar/control-flow source file into C17:

```sh
reaper compile examples/hello.rpr --emit-c build/hello.c
```

Build a host executable:

```sh
reaper compile examples/hello.rpr --native build/hello
```

Choose the C compiler and optimization level explicitly when needed:

```sh
reaper compile examples/hello.rpr --native build/hello --cc clang --optimization 2
```

The command invokes selfhost/compiler.rpr in the Reaper reference runtime. Python only owns command-line parsing, bounded process orchestration and file publication. It does not parse or lower Reaper source. Generated C17 links src/compiler_runtime.c (installed as libreaper_compiler_runtime by CMake) for checked signed-integer operations. An emitted C file can be built manually with:

```sh
cc -std=c17 -I include build/hello.c src/compiler_runtime.c -o build/hello
```

Build publication is atomic: temporary C/executable artifacts are produced beside the destination and moved into place only after the compiler succeeds. The host compiler is invoked with a fixed argument vector, no shell, a bounded timeout and explicit C17 flags. The command builds but does not execute the resulting program.

## Current executable subset

The Reaper-authored pipeline currently compiles its verified CFG slice: signed i64 literals and bindings, immutable/mutable local values, reassignment, checked +, -, *, floor //, floor %, scalar comparisons, when/otherwise, loop while and numeric emit. It preserves observable division-by-zero/overflow behavior and rejects values/opcodes without a native C17 implementation.

This is a working source-to-host-executable route for that subset, not whole-language feature parity. Strings, lists, indexing, each, arbitrary functions/calls, captures, general effects, ownership/drop, freestanding output, DABI64 object production and self-recompilation remain outside this command's supported backend. The reference interpreter and VM remain authoritative outside the explicitly tested native subset.

## Checked C17 runtime contract

The runtime exports rpr_add_i64, rpr_sub_i64, rpr_mul_i64, rpr_div_i64 and rpr_mod_i64. Every operation validates the result pointer, detects signed overflow and invalid division, implements Reaper's floor division/remainder convention, and leaves the caller's output untouched on failure.

The runtime is a separate C17 library and has positive, negative and signed-boundary tests. Generated source imports its public header rather than maintaining another embedded copy of the arithmetic implementation.

## Verification boundary

Passing the compiler CLI tests proves only the tested C17 CFG subset on the host toolchain used by that run. It does not qualify another target, the DAK kernel, an ELF/DABI64 executable, complete language parity or a self-hosted bootstrap. Those remain separate gates.
