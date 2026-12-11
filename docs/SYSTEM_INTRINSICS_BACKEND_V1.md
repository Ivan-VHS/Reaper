# Reaper System Intrinsic Backend v1

**Status:** native C17 intrinsic catalogue and request resolver implemented; the VOLT//15 intrinsic has a native runtime binding; general source-level intrinsic binding, full native lowering and runtime parity remain incomplete.
**ABI:** REAPER_INTRINSIC_ABI_VERSION = 1.
**Scope:** the 51 foundational operations across memory/data, control flow, host I/O, concurrency, compiler metadata and presentation/runtime dispatch.

## Architecture

The backend registry is a compiler-facing semantic boundary. It records each intrinsic's stable ID, canonical name, value/type arity, target set, required effects, capability grants, lowering destination, host ABI route and implementation status.

~~~text
.rpr source / typed AST
        |
        v
semantic intrinsic resolution
        |
        +-- arity and generic-argument validation
        +-- target-profile validation
        +-- effect-context validation
        +-- capability-manifest validation
        |
        v
ReaperIntrinsicPlan
        |
        +-- Canonical IR lowering
        +-- ReaperSystemHost v1 dispatch route
        +-- Pytyliki memory/native adapter
        +-- target platform adapter
        +-- explicitly unsupported lowering
~~~

The C17 API is in include/reaper/intrinsics.h and src/intrinsics.c. It is intentionally separate from ReaperSystemHost v1: no existing host ABI operation IDs or capability bits are changed.

## Resolution contract

reaper_intrinsic_resolve accepts a request with the intrinsic name, value-argument count, type-argument count, one target profile, available effects and granted intrinsic capabilities.

Resolution is deterministic and performs the following checks in order:

1. Request and output plan are non-null; exactly one known target is selected.
2. The intrinsic name exists in the v1 catalogue.
3. Value and type argument counts match the registered signature.
4. The target is allowed by the intrinsic descriptor.
5. Every required effect is present in the caller's effect context.
6. Every required capability is explicitly granted.

On failure the function returns a stable ReaperIntrinsicResult, clears the output plan and fills a bounded diagnostic. It never executes an intrinsic, silently adds an effect, escalates a capability or falls back to a different backend.

## The 51 intrinsic contracts

Canonical names are qualified by domain. The original short function names remain the conceptual source-level spellings; the qualified names prevent collisions in compiler and library namespaces.

| # | Canonical name | Backend route | Status |
|---:|---|---|---|
| 1 | mem.alloc | Pytyliki memory adapter | Adapter required |
| 2 | mem.free | Pytyliki ownership adapter | Adapter required |
| 3 | mem.copy | Pytyliki checked memory copy | Adapter required |
| 4 | mem.move | Pytyliki ownership transfer | Adapter required |
| 5 | mem.zero | Pytyliki zeroization | Adapter required |
| 6 | mem.align | Pytyliki checked alignment | Adapter required |
| 7 | type.sizeof | Compiler type layout | Compile-time contract |
| 8 | type.offsetof | Compiler type layout | Compile-time contract |
| 9 | unsafe.cast | Typed IR cast | IR lowering defined |
| 10 | value.init | Pytyliki typed initialization | Adapter required |
| 11 | flow.branch | Canonical IR branch | IR lowering defined |
| 12 | flow.loop | Canonical IR / CFG | IR lowering defined |
| 13 | flow.jump | Canonical IR jump | IR lowering defined |
| 14 | flow.call | Canonical IR call | IR lowering defined |
| 15 | flow.return | Canonical IR return | IR lowering defined |
| 16 | flow.match | Decision tree lowering | IR lowering defined |
| 17 | flow.switch | Jump table or decision tree | IR lowering defined |
| 18 | flow.await | Coroutine runtime | Not implemented |
| 19 | flow.yield | Canonical IR yield | IR lowering defined |
| 20 | flow.panic | Runtime panic path | Not implemented |
| 21 | io.open | ReaperSystemHost FS_OPEN | Host ABI route |
| 22 | io.read | ReaperSystemHost FS_READ | Host ABI route |
| 23 | io.write | ReaperSystemHost FS_WRITE | Host ABI route |
| 24 | io.close | ReaperSystemHost FS_CLOSE | Host ABI route |
| 25 | mem.mmap | Authorized platform mapping adapter | Adapter required |
| 26 | device.ioctl | Authorized device adapter | Adapter required |
| 27 | process.spawn | ReaperSystemHost PROCESS_SPAWN | Host ABI route |
| 28 | process.wait | ReaperSystemHost PROCESS_WAIT | Host ABI route |
| 29 | process.signal | ReaperSystemHost PROCESS_SIGNAL | Host ABI route |
| 30 | clock.now | ReaperSystemHost CLOCK_MONOTONIC_NS | Host ABI route |
| 31 | thread.create | ReaperSystemHost THREAD_SPAWN | Host ABI route |
| 32 | sync.mutex_lock | ReaperSystemHost SYNC_MUTEX_LOCK | Host ABI route |
| 33 | sync.mutex_unlock | ReaperSystemHost SYNC_MUTEX_UNLOCK | Host ABI route |
| 34 | atomic.load | Target atomic lowering | IR lowering defined |
| 35 | atomic.store | Target atomic lowering | IR lowering defined |
| 36 | atomic.compare_swap | Target compare-exchange lowering | IR lowering defined |
| 37 | channel.send | Structured channel runtime | Not implemented |
| 38 | channel.receive | Structured channel runtime | Not implemented |
| 39 | sync.barrier_wait | Synchronization runtime | Not implemented |
| 40 | thread.sleep | ReaperSystemHost THREAD_SLEEP | Host ABI route |
| 41 | meta.type_name | Compiler type metadata | Compile-time contract |
| 42 | meta.has_field | Compiler type metadata | Compile-time contract |
| 43 | meta.compile_time_assert | Compiler constant evaluator | Compile-time contract |
| 44 | meta.macro_expand | AST macro expander | Not implemented |
| 45 | meta.reflect | Runtime/type metadata | Not implemented |
| 46 | meta.serialize | Versioned serializer | Not implemented |
| 47 | meta.deserialize | Checked versioned deserializer | Not implemented |
| 48 | meta.hash | Canonical value hashing | Not implemented |
| 49 | debug.trace | Canonical IR trace point | IR lowering defined |
| 50 | opt.inline_hint | Optimizer hint | IR lowering defined |
| 51 | volt15.execute | Bounded Reaper-native VOLT//15 runtime dispatcher | Native runtime binding |

### VOLT//15 runtime dispatch (entry 51)

`volt15.execute` is the first native-runtime operation in the presentation domain. It accepts a module ID, a versioned `ReaperVolt15Context` and a caller-owned `ReaperVolt15Result`. Its gate requires a hosted target, `memory.read` + `memory.write` effects and the `memory.access` intrinsic capability. The route is `runtime.reaper_volt15.execute.v1`.

The implementation is split by ownership: `reaper_volt15` owns the fifteen handler functions and bounded serializers; `reaper_intrinsics` owns `reaper_volt15_execute_authorized`, which resolves the intrinsic plan before entering the runtime. The resolver remains a plan validator and does not itself execute handlers.

This integration does not add executable .rpr syntax or claim that the current scalar C17 AOT frontend lowers arbitrary VOLT15 source. That requires typed source operands, source maps and an explicit lowering implementation. The current backend API is callable through the native runtime boundary.

The status field is normative. IR lowering defined means the intended IR operation is named and can be resolved; it does not mean the current native C17 emitter generates the final machine instruction. Host ABI route identifies an existing ReaperSystemHost operation; source-level lowering and payload marshalling are still separate compiler integration work. Adapter required means Reaper must not perform the operation directly.

## Effect and capability rules

Effects describe what a function may do; capabilities describe what the embedding host grants. Both are required.

Examples:

- mem.alloc: allocate + memory.write, capability memory.alloc.
- unsafe.cast: unsafe, capability memory.unsafe.
- io.read: io + memory.write, capabilities fs.read + memory.access.
- process.spawn: process + io, capability process.control.
- clock.now: clock, capability clock.
- atomic.compare_swap: atomic, capability atomic.
- meta.serialize: serialize, capability serialize.

The runtime ReaperSystemHost has a second, independent capability mask. A Host ABI route must pass both the compiler intrinsic gate and the existing host operation gate before dispatch.

## Safety and semantic decisions

### Memory

- alloc returns an owned allocation handle, not an untracked ambient pointer.
- free consumes the allocation owner; repeated release and cross-owner release must be rejected by the Pytyliki adapter.
- copy requires non-overlapping source and destination ranges. Overlap must be rejected or use a separately named move-within operation.
- move transfers ownership; it is not a byte-copy operation.
- zero is not automatically a cryptographic erasure guarantee. Secret erasure requires a separately specified non-elidable zeroization contract.
- align validates power-of-two alignment and proves the aligned address remains inside the original allocation.
- sizeof and offsetof require a resolved target layout, never host sizeof for a different target.
- unsafe.cast requires both an unsafe effect and an explicit memory-unsafe capability.

### Control flow

branch, loop, jump, call, return, match and switch are compiler IR operations, not ordinary host function calls. match lowering must preserve exhaustiveness and binding semantics. switch may use a jump table only when the target and density make it valid. await requires a structured coroutine model; yield requires a specified generator/iterator state machine. panic needs a defined unwind/abort profile before becoming executable.

### Host I/O

File, process, clock and synchronization operations route through the pre-existing ReaperSystemHost dispatch API. Reaper does not issue raw syscalls, search for arbitrary native libraries, construct shell command strings or grant privileges. Process creation uses a structured executable path and argument vector. File access remains subject to host path/handle policy.

mmap and ioctl do not exist in System Runtime ABI v1 and therefore have no host operation ID. They remain adapter-only and are rejected unless a future versioned platform contract provides validated handles, range checks and explicit capabilities.

### Concurrency

Atomic memory order and data type constraints must be validated by the type checker before target lowering. A successful compare-exchange needs a well-defined result containing both success and the observed value. Channels and barriers require bounded queues, cancellation, close semantics and deadlock-aware structured lifetime rules; no ambient OS primitive is assumed.

### Metadata

sizeof, offsetof, type_name, has_field and compile_time_assert depend on canonical type metadata and target layout. Serialization requires explicit versioned schemas, bounded payloads and rejection of unknown or invalid fields. hash must define whether it hashes canonical semantic values or raw memory; raw object bytes are not a portable stable hash. Macros must expand syntax trees, not concatenate untrusted source strings.

## C API

~~~c
ReaperIntrinsicRequest request = {
    "io.open",
    2U,
    0U,
    REAPER_INTRINSIC_TARGET_HOSTED,
    REAPER_INTRINSIC_EFFECT_IO,
    REAPER_INTRINSIC_CAP_FS_HANDLE
};

ReaperIntrinsicPlan plan;
ReaperIntrinsicError error;

ReaperIntrinsicResult status =
    reaper_intrinsic_resolve(&request, &plan, &error);

/* A HOST_ABI_ROUTE plan identifies REAPER_SYSTEM_FS_OPEN. */
~~~

This call resolves and validates a plan only. The compiler must still validate typed operands, handle lifetimes, payload schemas and source spans, then lower to the selected backend.

## Build and verification

The native CTest target is native-intrinsic-backend.

~~~sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure -R native-intrinsic-backend
~~~

The tests cover the exact catalogue size, unique lookups, signature arity, effect and capability denial, target denial, unsafe gates, compile-time metadata routing and existing host ABI operation IDs. They do not claim machine-code emission, real syscalls, hardware memory access, coroutine execution or full source-language integration.


## Authorized host execution bridge (v1 extension)

The native C17 API now exposes `reaper_intrinsic_invoke_host`. It composes the previously separate resolver and SystemHost v1 dispatcher for intrinsics whose catalog entry is explicitly marked `SYSTEM_HOST` + `HOST_ABI_ROUTE`.

Execution sequence:

1. Resolve source-level request (signature, target, effects, intrinsic capabilities).
2. Reject plans without an executable SystemHost operation ID.
3. Invoke `reaper_system_invoke`, which independently validates host ABI, operation-specific host capability and the one-MiB input/output bounds.
4. Return host status and produced byte count; output length is initialized to zero on failure.

The bridge does **not** interpret operation payloads, perform raw syscalls, elevate privileges, or implement Pytyliki/platform-adapter intrinsics. Host adapters own operation-specific packet validation and may not retain buffer pointers after dispatch.

Verification adds `native-intrinsic-host-dispatch`: deterministic mock-clock dispatch, missing host-capability denial, and rejection of adapter-only `mem.alloc`. These are host-ABI bridge tests, not OS integration tests.
