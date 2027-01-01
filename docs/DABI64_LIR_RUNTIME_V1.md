# Reaper verified LIR to DABI64 runtime v1

**Contract:** \`reaper.dabi64-lir/v1\`  
**Implementation:** \`include/reaper/dabi64_lir.h\`, \`src/dabi64_lir.c\`  
**Status:** native bounded execution slice implemented; whole-language parity and self-hosted cutover remain incomplete.

## Pipeline

The module is lowered from the existing verified language IR. It does not introduce another parser, AST, name resolver, or source-language implementation.

\`\`\`text
.rpr source
  -> native parser
  -> verified HIR
  -> verified MIR / CFG
  -> verified LIR
  -> reaper_dabi_lower_lir
  -> verified DABI64 LIR module
  -> bounded C17 DABI64 runtime
\`\`\`

The LIR module owns one ordered function table and one target-independent instruction stream. Each function records its entry PC, contiguous code range, virtual-register count, local-frame count, and parameter-slot mapping. Basic-block jumps and branch destinations are translated to absolute PCs and checked to remain inside the owning function. Calls use a bounded argument vector and a statically resolved function or built-in target.

The source-level entry is the existing MIR/LIR \`dak_main\` function. This keeps top-level declarations, expressions, and output in the same compiler path as ordinary functions.

## Implemented value and operation profile

The runtime representation supports:

- unit, checked signed i64, boolean, UTF-8 text, arrays, iterators, and inline function references;
- constants, local load/store, unary and binary operations, list construction, indexing, direct calls, built-in calls, explicit emit/drop, iterator init/next/current, CFG jumps, conditional branches, and return;
- direct Reaper functions with positional arguments and return values;
- \`range\`, \`size\`, \`len\`, \`text\`, \`to_str\`, \`push\`, \`concat\`, \`extend\`, \`first\`, \`rest\`, \`sum\`, \`map\`, \`keep\`, \`filter\`, \`fold\`, and \`reduce\` for the supported array/value subset.

Integer arithmetic rejects overflow and division by zero. Floor division and modulo use the reference runtime's floor-based sign convention. List equality is structural and recursive within the configured depth bound. String size/index count Unicode scalar values, not UTF-8 bytes; invalid UTF-8 fails explicitly. Negative indexes are supported for arrays and strings. String comparison is deterministic by Unicode scalar order, which is preserved by lexicographic comparison of valid UTF-8.

The current native slice deliberately uses materialized, bounded arrays for \`range\`, \`map\`, and filtering operations. It does not claim the streaming/fused pipeline semantics of the broader reference runtime. Arrays and strings are heap-backed DABI64 objects; the scalar-only workspace path is separately documented in \`DABI64_RUNTIME.md\`.

## Ownership and cleanup

The runtime retains the existing DABI64 owned-value model:

1. A value copied into a frame or array receives an owned reference.
2. A function call copies its arguments into a new callee frame.
3. A returned value is copied to the caller before the callee frame is destroyed.
4. Each function frame owns all initialized virtual-register and local slots.
5. Normal return, arithmetic/type failure, invalid access, call-depth exhaustion, instruction-budget exhaustion, and host I/O failure converge on frame cleanup.
6. Iterator objects retain their source array and their current item; both references are released when the iterator is dropped.
7. Array/iterator reference cycles are rejected by the existing runtime before insertion.

This provides deterministic runtime resource release at function boundaries and error exits. It is not yet a static borrow checker or a complete region/affine ownership analysis. LIR \`DROP\` operations are preserved and executed, but the compiler does not yet insert last-use drops on every control-flow edge. Dynamic objects still use the existing bounded heap and reference counting.

## Limits and fail-closed boundaries

- Maximum functions, instructions, argument count, text bytes, frame slots, call depth, runtime objects, allocated bytes, collection items, and execution steps are bounded.
- Calls must resolve to a function or a recognized built-in in the verified LIR module. Dynamic host function loading, indirect function pointers, closures, and arbitrary FFI are rejected.
- The current profile rejects F64, maps/records, arbitrary generic types, async, exception handlers, and unimplemented host effects. Plain `/`, lazy `and/or`, and `??` are rejected until their floating-point or lazy CFG semantics are represented in verified LIR. Unsupported syntax or values fail before execution rather than falling back to Python.
- The DABI64 LIR module is a C17 runtime program, not yet a native machine-code/ELF compiler output. The existing scalar DAK assembly backend remains separately supported.
- The Python runtime remains the compatibility reference for constructs outside this native profile.

## Verification

Native CTest includes the direct module test and a CLI smoke test that executes the same source profile using \`reaper-c --run-dabi64-program\`. Where Python is installed, the separate \`python-dabi64-lir-differential\` test compares the native CLI stdout with the Python reference interpreter for the supported fixture and checks that unsupported F64 fails closed.

A Python-absent build should be configured and tested independently:

\`\`\`sh
cmake -S . -B build/no-python \\
  -DREAPER_BUILD_TESTS=ON \\
  -DCMAKE_DISABLE_FIND_PACKAGE_Python3=TRUE
cmake --build build/no-python --parallel
ctest --test-dir build/no-python --output-on-failure
\`\`\`

A passing Python-absent native job proves only the registered C17 runtime, compiler-slice, and native CLI targets. It does not establish full Reaper language parity, Python-free Studio/LSP/DAP, package tooling parity, or self-hosted compiler bootstrap. Those remain separate acceptance gates.
