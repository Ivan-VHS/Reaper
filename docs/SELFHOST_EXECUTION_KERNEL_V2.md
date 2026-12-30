# Reaper self-hosted execution kernel v2

**Status:** experimental, bounded implementation slice; not a stable language profile.  
**Entry point:** `selfhost/execution_kernel.rpr`  
**Conformance:** `selfhost/execution_kernel_v2_tests.rpr`, `selfhost/execution_kernel_native_smoke_v2.rpr`, `tests/test_selfhost_execution_kernel_v2.py`.

## Unified execution path

```text
source
  -> lexer_core.rpr
  -> program_parser_core.rpr
  -> Typed AST v1
  -> compiler.rpr semantic analysis
  -> verified multi-block reaper.ir.v1
       -> vm_core.rpr + runtime_core.rpr
       -> native_backend_core.rpr
            -> x86-64 System V GNU assembler source
                 -> host assembler/linker
```

The VM and native emitter consume the same verified IR module. They do not independently parse the source or define alternate language semantics.

## Syntax and semantic subset

### Iteration

`each item in [1, 2, 3] { ... }` accepts a homogeneous fixed `Array<i64>` literal. Lowering computes the array length once, maintains an integer index in a verified IR slot, performs a checked array read for each iteration, and emits ordinary CFG branches for the loop. `break` targets the exit; `continue` targets the increment block. The iteration binding is immutable within the iteration body.

Runtime ranges, slices, arbitrary iterators, mutation of the collection and non-i64 element types are not part of this slice.

### Deferred cleanup

`defer { ... }` registers a lexical cleanup block. Multiple cleanup blocks execute in last-in, first-out order when their owning block exits normally, and are emitted before function `yield`, `break` or `continue` transfers control out of the owning scope.

A deferred body cannot itself `yield`, `break` or `continue`; this prevents a cleanup action from escaping or replacing the transfer being performed. Cleanup registration is static and deterministic. This is not yet an ownership/drop system or exception-unwind runtime.

### Pattern matching

`match value { case 1 { ... } otherwise { ... } }` supports `i64` or `bool` subjects, scalar literal cases, duplicate-pattern rejection and at most one final `otherwise` arm. Lowering emits a sequence of scalar comparisons and CFG branches. The statement form does not produce a value.

Guards, ranges, destructuring, nested patterns, exhaustiveness proofs without `otherwise`, and expression-valued matches are not implemented.

### Functions

`craft name(a, b) { ... yield result }` defines a statically resolved function. The current contract supports at most six `i64` parameters and an `i64` return value. A function must yield an `i64` on every statically recognized path. Direct calls may be forward or recursive; indirect calls, function values, closures, generics, variadic signatures and aggregate returns are not implemented.

The module's versioned `reaper.ir.v1` envelope may contain a fifth field:

```text
[
  "reaper.ir.v1",
  module_name,
  main_entry_block_id,
  basic_blocks,
  [
    [function_name, parameter_binding_ids, function_entry_block_id, "i64"]
  ]
]
```

Function bodies live in the same verified block table as the module entry. The function table assigns names, ordered parameter bindings, entry blocks and the result type. IR call operations carry a function name plus ordered value operands; argument instructions read the current frame's ordered parameters.

## Runtime and resource contracts

The Reaper-authored VM creates isolated value and memory-slot tables per call frame. Calls share the instruction budget and output sequence. The versioned `reaper.runtime-limits.v1` record makes all four execution budgets explicit:

`["reaper.runtime-limits.v1", max_steps, max_outputs, max_call_depth, max_collection_items]`.

- `max_steps` must be a positive integer.
- `max_outputs` must be a non-negative integer.
- `max_call_depth` must be between 0 and 64 nested calls. The entry function starts at depth zero; the limit counts calls below it.
- `max_collection_items` must be between 0 and 4096, matching the current verified fixed-array IR ceiling.

`kernel_run_with_limits` and `vm_execute_with_limits` accept the versioned record. The original `kernel_run`, `vm_execute` and `vm_run_function` entry points remain available and preserve the v2 result envelope; their compatibility policy uses a 64-frame call ceiling and 4096 items. Invalid limits fail before IR execution. The VM reports separate step, output, depth and collection-limit errors. Array reads continue to check bounds.

The runtime core also aligns integer admission and truthiness with the reference runtime for the currently supported scalar/array values: booleans are not i64 values, and false, zero, nothing, empty text and empty arrays are falsy. Runtime arithmetic retains checked signed-i64 overflow and division-by-zero behavior from v1.

## Native backend

The Reaper-authored native emitter consumes the same verified module and returns `reaper.native-assembly.v2` for **x86-64 System V ELF**. It emits stack-based function frames, up to six integer register arguments, internal direct calls, integer returns, inline fixed-array storage, bounds checks, comparisons, branches, loops and integer output.

The artifact is GNU assembler source, not an object file or executable. The host assembler/linker still creates the binary. The backend is not yet a general target-independent instruction selector, register allocator, object writer, relocation engine, linker, loader or cross-architecture backend. DAK DABI64, Windows x64, AArch64 and RISC-V are not qualified by this increment.

## Test fixture

The Reaper fixture `selfhost/execution_kernel_v2_tests.rpr` compiles and executes a combined program that:
- iterates an integer array with `each`;
- dispatches through `match`;
- calls a normal function and a recursive factorial function;
- registers two deferred cleanups and checks LIFO output;
- rejects a non-array iterable, wrong function arity, missing return and control transfer from a deferred block.

The native smoke fixture emits assembly from the same source. On Linux, `tests/test_selfhost_execution_kernel_v2.py` assembles and executes that text and checks the output sequence `12, 120, 99, 2, 1`.

A committed fixture or generated assembly string is not itself proof of a passing run. Native qualification is complete only when the relevant GitHub Actions job passes on the declared runner.
