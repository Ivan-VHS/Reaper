# Reaper as a systems-programming language

**Contract:** `reaper.systems-language.v1`  
**Status:** first native systems-algorithm conformance slice added; full freestanding `.rpr` compilation remains a separate milestone.  
**Language authority:** [Language Canon](LANGUAGE_CANON.md)  
**Compiler architecture:** [System Core](../ARCHITECTURE.md)

## Purpose

Reaper should be able to author the algorithms and services that sit close to an operating system, not only describe application flows. The language must make integer width, memory ownership, address spaces, effects, ABI, target and runtime assumptions explicit.

This profile does not move kernel policy into the compiler. Reaper owns source semantics, types, IR, diagnostics, optimization and target lowering. The operating system owns privileged execution, scheduling, virtual-memory mappings and device policy. Drivers and hardware providers own their physical resources behind versioned interfaces.

## One language, one compiler graph

All execution profiles share the canonical Reaper frontend and semantic model:

```text
.rpr source
  -> lexer / parser
  -> canonical AST and source map
  -> name, type, ownership and effect analysis
  -> verified typed FlowIR / CFG
  -> target-independent optimization
  -> target lowering and ABI validation
  -> object / executable image
  -> selected host or freestanding runtime
```

Studio, CLI, LSP, DAP and build tooling are clients of these compiler services. They must not introduce their own parsers, type rules or IR authorities.

## Execution profiles

| Profile | Intended workload | Runtime rule |
|---|---|---|
| `hosted` | CLI, desktop, server and user applications | Host services are accessed through explicit capabilities. |
| `freestanding` | Boot stages, firmware and bare metal | No implicit OS, libc, allocator, thread system or startup runtime. |
| `kernel` | Kernel core and privileged services | Privileged operations require target-specific unsafe boundaries and kernel capabilities. |
| `driver` | Device drivers and queues | DMA, MMIO and interrupt lifetimes are explicit and provider-validated. |
| `realtime` | Bounded-latency control | Allocation, blocking and unbounded work are rejected or budgeted. |

A build manifest chooses the profile and target. The source file does not silently acquire privileged access because it contains a hardware-looking identifier.

## Systems-memory native slice

The first source-level slice is in [`examples/native_systems/memory_core.rpr`](../examples/native_systems/memory_core.rpr). It uses the existing Reaper native systems pipeline and covers:

- power-of-two validation;
- checked alignment up/down;
- half-open address-range validation;
- range containment and overlap;
- bounded arena reservation with caller-supplied capacity;
- page index, page offset and page-span counting.

The sample's conformance driver exercises boundary and overflow cases. The corresponding test compiles the `.rpr` source through the Reaper-authored native backend, assembles it, executes it and compares the scalar results.

### Exact limits of this slice

- Values use the native compiler's current signed `i64` subset. The address domain is therefore non-negative and bounded by `INT64_MAX`; this is not yet a complete `usize/u64` physical-address model.
- The routines operate on numeric ranges and offsets. They do not dereference pointers, map physical memory, access MMIO, allocate an OS heap, execute syscalls or manipulate page tables.
- The current native systems executable path emits x86-64 System V ELF for a hosted Linux process. It is not the freestanding `reaper os` path and does not prove that a kernel image boots.
- The existing `reaper os` driver still accepts C17 and assembly sources only. A source extension alone must never be treated as native code generation.

## Required language capabilities

### Types and layout

The systems profile needs fixed-width `i8…i128` and `u8…u128`, `usize/isize`, checked and wrapping arithmetic, fixed arrays, slices, structs, enums, function pointers and opaque handles. Target data layout must define size, alignment, field offsets, padding, endianness and calling convention. Disk and network formats must use fixed-width fields rather than host-sized integers.

Address spaces must be nominally distinct: virtual address, physical address, user pointer, kernel pointer, MMIO region and DMA address must not be interchangeable integers. A pointer value is not proof that memory is mapped, aligned, initialized or safe to access.

### Ownership and lifetime

Owned buffers, mappings, locks, interrupt registrations, DMA buffers and device handles need explicit owner and lifetime. Mutable borrows must prevent invalid aliasing; released resources must not be reused. Destruction must be deterministic, with no hidden collection or finalizer dependency in `freestanding`, `kernel` or `driver` profiles.

### Effects and unsafe boundaries

Filesystem, process, network, clock, MMIO, DMA, IRQ, FFI and privileged CPU operations are declared effects. Capabilities are granted by the selected host, kernel or driver provider—not by the language source itself.

`unsafe` is local and reviewable. Every unsafe operation declares its preconditions, postconditions, target constraints and required capability. Volatile access is not a substitute for atomics or memory barriers.

### Concurrency and interrupts

Tasks, threads, atomics, channels, locks and cancellation need explicit memory-order and blocking semantics. Interrupt context must reject allocation, blocking, ordinary runtime calls and unbounded loops. The language can express scheduling intent; the host scheduler remains the owner of real scheduling policy.

## Native backend milestones

1. Connect fixed-width integer and aggregate types to the canonical AST, type checker, FlowIR and native lowering.
2. Add a verified layout engine for structs, arrays, unions limited to explicit FFI/unsafe contexts, and target ABI records.
3. Add ownership, borrow, region and deterministic-drop analysis with negative tests for use-after-release and aliasing.
4. Add address-space types and explicit volatile/MMIO, atomics, memory fences and constrained inline assembly operations.
5. Add profile/effect verification so freestanding code cannot accidentally import hosted runtime services.
6. Extend native lowering from the hosted x86-64 System V slice to a freestanding target contract, including `_start`, stack setup, panic/abort policy and no-libc runtime rules.
7. Emit relocatable objects and relocations directly or through a qualified toolchain adapter; validate ELF sections, symbols, alignment, permissions and ABI notes.
8. Add target-qualified AArch64 and RISC-V suites, emulator boot tests and only then hardware-in-the-loop qualification.

Each milestone needs positive and negative source fixtures, stable diagnostics, deterministic artifacts and target-specific evidence. A parser accepting a construct or a capability registry containing its name is not implementation evidence.

## Build and evidence

The existing hosted native systems route can be exercised with the repository's native systems tests. The freestanding C/assembly bootstrap remains available independently through `python -m reaper os doctor`, `python -m reaper os check freestanding/reaper-os.json` and `python -m reaper os build freestanding/reaper-os.json`.

Do not describe the current state as a complete Reaper kernel compiler. This contract records the migration path and the exact boundary between the native `.rpr` slice and the existing freestanding bootstrap.
