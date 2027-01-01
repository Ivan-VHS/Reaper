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

The current frontend-to-HIR/MIR/LIR pipeline and DAK assembly emitter remain
scalar-focused. reaper_dabi_lower_ir lowers the canonical scalar integer IR
to runtime bytecode; it does not yet lower HIR/MIR/LIR calls, lexical ownership,
each, break/continue cleanup edges or host resources into the runtime
executor. The parser can represent those constructs, and the runtime can
execute iterator operations through its runtime-call API, but source-level
lowering between those layers remains unfinished.

## Remaining integration work

1. Select one canonical tagged value and call-frame ABI, then provide explicit
   adapters for the existing module ABI and DAK assembly entry convention.
2. Lower HIR/MIR/LIR runtime calls into verified DABI64 runtime instructions.
3. Insert owned-value drops on normal, return, break, continue and error edges.
4. Connect each lowering to iterator begin/next and per-item lifetime rules.
5. Add source-level file capability typing and lowering into the implemented
   DABI64 file.open/file.read/file.close runtime calls.
6. Define UTF-8 validation and Unicode string indexing semantics.
7. Add differential and end-to-end tests against the Python reference runtime,
   and validate native execution under sanitizers and all supported toolchains.

No Python runtime is loaded by the C17 runtime executor. Python remains the
reference implementation for language features not yet lowered natively.
