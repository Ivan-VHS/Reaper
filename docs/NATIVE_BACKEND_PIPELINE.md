# Native program-to-DABI64 pipeline

## Integrated path

The C17 command-line compiler now has one explicit compilation path for complete
Reaper source files:

1. reaper_parse_program builds the program AST, including declarations,
   functions, calls, lists, indexing, branches, loops, and return/output statements.
2. reaper_hir_build resolves names, lexical scopes, mutability, function
   parameters, call arity, expression types, and control-flow conditions.
3. reaper_mir_build lowers the checked HIR into target-independent control flow.
4. reaper_lir_build assigns virtual registers, local slots, argument slots,
   and explicit basic blocks.
5. reaper_codegen_dak_dabi64_lir emits x86-64 GNU assembly for the supported
   scalar DAK DABI64 v1 subset.

The frontend, HIR, MIR, LIR, and code generator are built as
`reaper_native_backend`, linked directly into the C17 `reaper-c` executable.
The frontend/IR check and backend emission are separate commands:

```sh
reaper-c --check-program examples/native/program.rpr
```

This command parses a complete `.rpr` unit, performs native HIR name/type/scope
checks, builds and verifies MIR, builds and verifies LIR, then prints a compact
stage summary. It does not execute the program or claim that every LIR operation
has a native machine-code lowering. The backend emission path is:

    reaper-c --emit-asm --target dak-dabi64-v1 examples/native/program.rpr -o program.s

The compiler reports the failing phase and node/line context and releases
frontend and IR allocations on every exit path.

## Implemented backend boundary

The current DABI64 LIR emitter handles the scalar subset documented in
include/reaper/codegen_dak_lir.h: i64 locals and parameters, direct craft
calls, checked arithmetic, comparisons, when, loop while, and direct
function calls through ::. The code generator validates module shape,
register/slot bounds, call layouts, and arithmetic failure paths before it
finishes the assembly.

The program parser and HIR/MIR/LIR can represent lists, indexing, iteration,
built-in calls, strings, and emit. Representation in an IR is not the same
as native execution support. The current native emitter deliberately rejects
operations whose runtime implementation is not linked.

## Runtime work still required

This pipeline integration does not claim a complete language runtime.
The DABI64 call-frame value contract currently exposes unit and i64;
string and collection objects do not yet have a complete native ownership and
lifetime contract. The native backend still rejects:

- string construction, concatenation, and length operations;
- list allocation, indexing, mutation, and destruction;
- iterator creation, advancement, and current-element access;
- built-in collection pipelines such as map, keep, fold, and range;
- emit and host I/O.

Those features require an actual runtime ABI, not generated placeholders:
tagged values and object headers, checked allocation, explicit ownership or
reference-counting rules, bounded collection APIs, iterator state, host I/O
dispatch, runtime status propagation, and C tests for success and failure
paths. The LIR backend must then lower each runtime operation to that ABI and
link the runtime into the generated executable.

The Python reference runtime and its hosted native compilation path remain
separate implementations; they are not silently substituted for the C17
DABI64 runtime.

## Verification

CMake now builds the native backend and registers the existing program-parser,
HIR, MIR, LIR, and DABI64 codegen tests. On Linux x86-64 it also runs the
end-to-end assembly/link smoke test against examples/native/program.rpr.


## Runtime execution path added

The CMake build also provides reaper_dabi64_runtime, a bounded C17 tagged-value
runtime and verified runtime-program executor. The command
reaper-c --run-dabi64 examples/native_expression.rpr executes the currently
supported scalar expression through canonical IR lowering and the runtime VM.

The runtime API supports owned byte strings, nested arrays with cycle
prevention, iterators retaining their source, bounded value frames, runtime
calls and partial-write-safe emit. It is tested separately from the
assembly emitter.

This does not yet make the DAK assembly backend dynamically typed. The
assembly ABI (dak_abi.h), extension-module ABI (dabi64.h) and runtime VM ABI
(dabi64_runtime.h) still have distinct value layouts. HIR/MIR/LIR
runtime-call lowering and compiler-generated ownership cleanup must be
implemented before strings, arrays, iterators or host I/O can be emitted as
native machine code. The native assembly backend continues to reject those
operations instead of generating stubs.
