# DABI64 native runtime

Status: a bounded C17 runtime-value layer and runtime-program executor are now
implemented and built as reaper_dabi64_runtime. The source-level compiler
pipeline is only partially connected to it; this document distinguishes the
working runtime API from the remaining compiler integration.

## Runtime value model

include/reaper/dabi64_runtime.h defines the runtime's internal value model:

- unit, signed 64-bit integer and boolean values;
- owned byte strings with view and concatenation operations;
- dynamic arrays of tagged values, including nested arrays;
- iterators that retain their source array and return owned element copies;
- value-copy/drop operations and a cleanup frame for temporary values.

Heap objects use reference counting. Arrays hold owned copies of inserted
values. Direct and indirect reference cycles are rejected, including a cycle
formed by inserting an iterator that retains the destination array. Runtime
configuration bounds live objects, allocated bytes, array item counts and
frame slots. Destruction returns REAPER_DABI_RUNTIME_BUSY while objects or
frames remain live.

Strings are byte sequences at this stage. UTF-8 validation, Unicode scalar
indexing and language-level string slicing are not implemented here.

An initialized runtime is address-stable: callers must not copy or move its
struct while any object or cleanup frame is alive. Values belong to the runtime
that created them; dropping a heap value through another runtime leaves the
value intact. Value-copy destinations must first be initialized with
reaper_dabi_unit(), and an already-owned destination is rejected rather than
silently overwritten.

## Runtime calls and execution

The runtime call table exposes:

- array.new, array.push, array.get, array.length;
- iterator.begin, iterator.next;
- string.concat, string.length;
- file.open, file.read, file.write, file.close;
- emit.

emit supports unit, i64, boolean and string values. It writes through the
host's write callback to descriptor 1, retries partial writes, and rejects
failed, zero-progress or over-reported writes.

File I/O is bridged through the host's open/read/write/close callbacks and a
bounded table of 128 descriptors. The table is allocated lazily on first open,
so runtimes that do not use files consume no descriptor-table budget. Guest code receives an opaque `REAPER_DABI_TAG_FILE`
value, never a raw host descriptor. Copies retain the same runtime-owned
handle; explicit close invalidates it for every copy. Dropping the final handle
attempts an automatic close. If the host rejects that close, the descriptor
remains in the runtime table and `reaper_dabi_runtime_destroy` retries it; a
failed cleanup leaves the runtime initialized so the caller can retry.

`file.open(path, flags)` requires an owned string path and returns an opaque
file value. `file.read(handle, capacity)` returns an owned byte string, with
an empty string representing EOF. Read capacities must be non-zero; individual
reads are capped at 64 KiB and
host-reported byte counts larger than the requested capacity are rejected.
`file.write(handle, bytes)` writes an owned byte string to the host descriptor,
retries partial writes, and returns the completed byte count. A host error,
zero-progress write or over-reported byte count fails with an I/O error.
`file.close(handle)` only invalidates the handle after the host confirms the
close. Path policy and flag interpretation remain host responsibilities.

include/reaper/dabi64_program.h and src/dabi64_program.c define a verified,
step-limited runtime-program executor. It supports checked i64 arithmetic,
string constants, runtime calls, jumps, boolean conditional branches and
return. File calls are available to verified `CALL` instructions using the
same descriptor table as direct host dispatch. All value slots are held in one
cleanup frame and released on every exit path. The tests include an iterator
loop over strings with host output and a verified file open/read/write/close
program over mock host callbacks.

The command-line option
reaper-c --run-dabi64 examples/native_expression.rpr lowers the currently
supported integer-expression IR into a runtime program and executes it
through this C17 runtime. It is an executable scalar path, not yet a
source-to-runtime compiler for all Reaper statements.

## Caller-owned execution workspace

`reaper_dabi_program_execute_with_workspace` accepts a caller-owned
array of `ReaperDabiValue` slots. The workspace must be correctly aligned,
contain at least `program.slot_count` entries, and not overlap the result/error
outputs, runtime, program descriptor, or instruction stream. It must remain
alive for the complete synchronous call. The executor borrows it, never
reallocates or frees it, and drops every initialized slot before returning.
The same storage can therefore be reused by a later invocation.

For scalar programs that use only inline integer/boolean values, caller-owned
workspace execution performs no runtime heap allocation: the VM frame itself
does not call `malloc`, `realloc` or `free`.
This is deliberately narrower than a blanket zero-allocation claim. Runtime
calls that create strings, arrays or iterators still allocate owned objects
through the current bounded heap path. Those operations retain their existing
allocation limits and explicit failure statuses.

The existing `reaper_dabi_program_execute` API remains available
and continues to use runtime-managed frame storage.

## Build and tests

The CMake target reaper_dabi64_runtime builds the runtime and program
executor. The native test suite registers:

- runtime ownership, strings, arrays, iterators, opaque file handles, descriptor
  cleanup/retry, cycle rejection and bounds;
- runtime-program execution and iterator/emit behavior;
- CLI lowering and execution through --run-dabi64;
- the separate versioned module ABI tests.

The module ABI implementation in src/dabi64.c remains independently built
as reaper_dabi64_module_abi.

## Verified HIR/MIR/LIR module execution

The additive `reaper.dabi64-lir/v1` module runtime now lowers the existing
verified LIR function/CFG model into one bounded DABI64 execution module.
It covers the declared i64/bool/UTF-8 text/array profile, direct functions,
static built-ins, local slots, list indexing, iterators, emit, conditional
branches and return. See [DABI64_LIR_RUNTIME_V1.md](DABI64_LIR_RUNTIME_V1.md)
for the precise value, ownership, limits and fail-closed contracts.

The native source command is:

```sh
./build/reaper-c --run-dabi64-program examples/path/to/program.rpr
```

This is a new native C17 route, not a Python launcher or fallback. Unsupported
types and dynamically resolved calls are rejected. Function frames retain
owned values and drop them deterministically on return and runtime error.
The runtime still uses bounded heap objects for strings, arrays and iterators;
the workspace API above only removes frame-slot heap allocation from scalar
DABI64 program execution.

## ABI boundary that is still open

The repository currently contains three different value/calling conventions:

1. include/reaper/dak_abi.h: the 16-byte unit/i64 value and 48-byte frame
   consumed by the DAK x86-64 assembly backend.
2. include/reaper/dabi64.h: the 24-byte ReaperDabi64Value and versioned
   host/module callback ABI for extension modules.
3. include/reaper/dabi64_runtime.h: the runtime executor's tagged
   ReaperDabiValue, object references and cleanup-frame API.

These types are intentionally not cast between each other. A canonical ABI
and explicit marshalling/lowering contract are still required before generated
DAK assembly can directly call the dynamic runtime.

The legacy `reaper_dabi_lower_ir` entry remains a scalar integer-IR bridge,
and the DAK assembly emitter remains scalar-focused. The additive
`reaper_dabi_lower_lir` module lowers a verified, bounded source LIR profile
with direct functions, calls, collections, text, iterators and CFG control flow
into the C17 runtime-program executor. It is not yet a machine-code/ELF
backend for arbitrary LIR. Static ownership analysis, compiler-generated
last-use drops on every CFG edge, floating-point and other unsupported
semantics remain outside this profile.

## Remaining integration work

1. Select one canonical tagged value and call-frame ABI, then provide explicit
   adapters for the existing module ABI and DAK assembly entry convention.
2. Expand the verified LIR/DABI64 profile to additional types, effects and
   source operations; floating-point, records/maps, lazy operators and dynamic
   calls remain explicitly unsupported.
3. Add CFG liveness/ownership analysis and compiler-generated last-use drops on
   normal, return, break, continue, cancellation and error edges. Function-frame
   cleanup is deterministic at runtime but is not a static borrow checker.
4. Add host descriptor ownership and open/read/close dispatch; those callbacks
   are declared in the host structure but are not yet exposed as runtime calls.
5. Connect the bounded DABI64 runtime-program representation to verified
   machine-code/ELF lowering without bypassing the canonical LIR verifier.
6. Add broader differential and end-to-end tests against the Python reference
   runtime, and validate all native targets under sanitizers and supported
   toolchains. UTF-8 scalar validation/indexing is implemented for the current
   LIR text profile; raw byte strings in the lower-level value API remain a
   separate contract.

No Python runtime is loaded by the C17 runtime executor. Python remains the
reference implementation for language features not yet lowered natively.
