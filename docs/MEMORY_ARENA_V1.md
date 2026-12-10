# Reaper bounded memory kernel v1

**Contract:** `reaper.memory/v1`  
**ABI constant:** `REAPER_MEMORY_ABI_VERSION == 1`  
**Implementation:** native C17 leaf library (`reaper_memory`) plus an opt-in arena-backed native expression parser  
**Status:** source and CTest coverage added on PR #748; CI verification is pending. Compiler-wide allocation migration remains a separate acceptance step.

## Ownership

Reaper owns this API and its public ABI. The design adopts the useful boundaries exercised by Pytyliki's memory subsystem—typed borrowed views, checked slices, fixed-capacity arenas, checkpoints and telemetry—without linking to Pytyliki or copying its implementation.

The arena is a bounded allocation region, not a garbage collector or a general-purpose heap. The caller controls its lifetime and capacity. Views borrow storage and never retain, allocate, or free it.

## Arena contract

- `reaper_arena_init` attaches caller-owned storage and performs no allocation.
- `reaper_arena_create` obtains one fixed-capacity backing block through a matched allocator pair or the C runtime's `malloc/free`.
- Individual arena allocations cannot be freed. A successful allocation advances the cursor exactly once.
- A request must have a non-zero size and power-of-two alignment. Capacity, pointer arithmetic, alignment padding, allocation counters and end offsets are checked before state is changed.
- Capacity exhaustion and backing-allocator failure are distinct statuses. A failed request leaves the cursor, high-water mark and allocation count unchanged.
- Marks are tied to the address and epoch of the arena that created them. A mark from another arena or from before a reset is rejected. Rewind is monotonic toward an earlier cursor; it cannot move the cursor forward.
- Normal reset invalidates all marks and allocations but retains the high-water statistic. Secure reset wipes the high-water range before invalidating it.
- Destroy releases only arena-owned backing storage. The secure destroy variant wipes the high-water range first. Caller-owned storage is never freed.

The API is not internally synchronized. A mutable arena must be confined to one thread or externally synchronized. Do not copy or move a live arena object, reinitialize it without first destroying it, or place its backing storage over the arena control structure. Pointers returned by the arena become invalid after rewind past their allocation, reset, or destroy.

## Typed view contract

A view records a pointer, element count, element size, stride, accessible byte extent, nominal type and read-only flag. Construction verifies:

1. the type is known and the stride is at least the element size;
2. the last element offset and required byte extent do not overflow;
3. the claimed extent covers every element;
4. the numeric pointer range does not wrap the address space;
5. only declared flags are present.

Slicing uses checked element counts and byte offsets. Reads and writes use `memmove`, so backing storage does not need natural alignment and overlapping source/destination ranges are handled safely. Writes to read-only views are rejected.

A view cannot prove that an arbitrary pointer refers to mapped, live memory. The caller must provide a valid backing object for the full claimed extent and keep it alive for the entire view lifetime.

## Native parser consumer

The native parser exposes `reaper_parse_expression_in_arena` as an opt-in consumer. The existing `reaper_parse_expression` API and heap ownership contract are unchanged.

For the arena path:

- The AST node table and each node's copied text are allocated from the supplied arena.
- Node-table growth allocates a larger table inside the arena and copies the live nodes. Superseded tables remain reserved until the arena is reset or destroyed; this trades bounded peak space for simple, predictable ownership.
- The resulting `ReaperAst` is a borrowed view into the arena. Do not pass it to `reaper_ast_free`. Keep the arena alive and do not rewind/reuse storage that contains the AST while it is in use.
- If parsing fails after allocating any nodes, the parser rewinds to its entry mark. Allocations that existed before the parse call are preserved.
- Heap-backed and arena-backed parsing are expected to produce identical node kinds, links, text, source byte spans, line and column values.

This is the first actual native consumer of `reaper_memory`; it is deliberately opt-in. The parser does not silently change allocator policy for existing callers.

## Failure and mutation guarantees

All fallible operations return a stable `ReaperMemoryStatus`. Output pointers are cleared before allocation attempts. Validation happens before mutation; rejected arena allocations and view writes do not partially update state or memory.

## Verification scope

The native C test targets cover aligned allocations, capacity exhaustion, zero-size and invalid-alignment requests, zero-capacity arenas, mark ownership, stale epochs, rewind clearing, secure reset/destroy, custom allocator failure/lifecycle, typed strided views, slicing, read-only writes, malformed flags, invalid types, integer/address-overflow boundaries, heap-versus-arena parser parity, parse-failure rollback, and arena-capacity rollback.

## Adoption boundary

This library is available to the native runtime through the `reaper_core` link interface. It does **not** silently replace the current AST, token, VM or resource-runtime allocators. Those structures have existing ownership and ABI contracts; each migration must be separately designed, tested against its callers, and compared against the legacy behavior. The memory kernel is a foundation, not evidence that compiler-wide arena allocation has already been completed.
