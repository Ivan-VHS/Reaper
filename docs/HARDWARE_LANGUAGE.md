# Reaper as a systems and hardware language

**Language authority:** [Reaper Language Canon v1](LANGUAGE_CANON.md)  
**Author and project maintainer:** Ivan-VHS  
**Status:** Reaper-native Typed Registry v1 and first checked MMIO adapter contract; first-class aggregate grammar and native lowering remain separate milestones  
**Scope:** language, compiler, runtime, embedded targets and Reaper Studio

All source-level constructs described here are subordinate to the [Language Canon](LANGUAGE_CANON.md). A hardware example or target proposal is not accepted `.rpr` syntax until it has a versioned grammar rule, semantic/type/effect contract, implementation and conformance tests.

Reaper is being repositioned from a flow-first general-purpose language toward a systems language for firmware, embedded software, platform services and hardware-adjacent development. The existing .rpr surface and Python runtime remain part of the compatibility product while a native compiler path grows toward the canonical execution route.

This document separates what is already in the repository from the target design. A syntax proposal or registry entry is not an implemented compiler feature.

## Product contract

Reaper should make low-level work inspectable and explicit:

- target architecture, ABI, memory map and linker layout are named in the build profile;
- ownership, mutability, lifetimes, effects and hardware capabilities are visible;
- memory accesses have explicit width, alignment, byte order and ordering semantics;
- dangerous operations require an explicit capability and an OS/platform adapter;
- generated IR, assembly, object metadata, stack use and linker maps are inspectable;
- the same source can be checked on a host, simulated, cross-compiled and then qualified on hardware;
- compatibility is maintained through versioned language, ABI and target contracts.

The language is not allowed to imply that user-space code can safely access arbitrary physical addresses, install drivers, flash a board or enter kernel privilege on its own.

## What exists today

| Area | Evidence-backed repository state | Boundary |
|---|---|---|
| Reaper source language | .rpr lexer, parser and Python reference runtime | Python remains the broad compatibility implementation |
| Native compiler | scalar AOT subset emits C17 and invokes a host GCC/Clang-compatible compiler | no full native parity, no direct ELF/PE/Mach-O emitter |
| C17 core | native lexer, expression parser, owned AST, checked integer IR, constant folding and limited lowering | IR and parser cover only a small subset |
| QCS | separate hardware-domain lexer/parser and JSON AST | design/validation frontend, not device execution |
| Embedded workbench | MCU profiles, Flash/SRAM maps, linker-script generation and cross-compiler process invocation | no board flashing or physical MMIO |
| Reaper-native Hardware Workspace v1 | Reaper-source contracts for target tuples, typed manifests, section maps, budgets, inspection IR, simulator plans, debug snapshots and authorization preflight | no target-qualified backend, live probe, physical MMIO or OS authorization |
| Reaper Firmware Backend v1 | Fifteen Reaper firmware domains and a C17 adapter-driven full-image update transaction with backup, bounded write, read-back and rollback | no production vendor adapter, source-level .rpr lowering or physical-board qualification |
| Studio | Windows editor/debugger foundation plus a Systems/Hardware overview showing MCU profiles and current access limits | no live device inspector or complete hardware IDE |
| Native capability catalogue | versioned module and operation descriptions with a small set of C primitives | catalogue entries are not automatically executable handlers |

## Shared source-coordinate contract — implemented in the Python reference path

The Python `.rpr` lexer now attaches a shared `SourceSpan` to every token,
including EOF. Parser nodes expose the span of their originating token, and
lowered canonical-IR instructions retain that span through jump patching.
Instructions also carry an explicit `origin_span` and an immutable
`expanded_from` provenance tuple for future macro/lowering expansions.

The coordinate convention is fixed:

- character offsets are zero-based Unicode code-point offsets with half-open
  `[start, end)` ranges;
- UTF-8 byte offsets are stored independently in `[byte_start, byte_end)`;
- line and column positions are one-based, with exclusive end coordinates;
- deterministic `CanonicalIR.as_dict()` / `to_json()` output includes a
  versioned IR projection and an instruction-indexed source map.

This is an implemented source-traceability slice of the Python compatibility
compiler, not yet a claim that native C17 IR, optimization passes, macro
expansion or every backend preserves full provenance. The C17 IR currently
has its own limited line/column fields and requires a separate versioned
migration. Existing manually constructed tokens and IR instructions without a
span remain accepted for compatibility.

## Target language layers

1. **Core syntax and semantics.** Keep craft, make, vary, change, yield, emit and :: source compatibility. Add system constructs only through a versioned grammar and semantic contract.
2. **Type and effect system.** Fixed-width integers (u8 through u128, i8 through i128), usize/isize, pointer and reference types, arrays/slices, structs, enums, tagged unions, function pointers, atomics, explicit result/error types, address-space qualifiers and physical units. Hardware and OS effects are part of function signatures.
3. **Ownership and resource lifecycle.** Immutable bindings by default; affine/linear ownership for DMA buffers, mappings, locks, interrupts, handles and device sessions; deterministic defer/drop semantics; borrow checking that prevents overlapping mutable aliases and use-after-release.
4. **Memory model.** Stack, static, heap, region/arena and device memory are distinct. volatile is not treated as a substitute for atomics or memory barriers. Alignment, aliasing, initialization, endianness, packed layout and lifetime rules are checked explicitly.
5. **Hardware surface.** Typed MMIO register blocks, bitfields, port I/O where supported, interrupt declarations, DMA buffer lifecycle, bus transactions, timers, watchdogs, cache maintenance, atomics and architecture-specific intrinsics. Every operation is capability-gated and target-checked.
6. **Effects and privilege.** Separate pure code from io, mmio, irq, dma, clock, process, network and unsafe effects. A program requests capabilities in its manifest; the host kernel/driver decides whether to grant them.
7. **Native compiler.** Canonical versioned IR with source maps; HIR for typed operations; MIR/CFG for control flow, ownership, drops and effects; target lowering; optimization passes with verified invariants; backend to host C17 during migration, then a native code/object backend; linker and firmware image metadata.
8. **Runtime profiles.** Hosted, freestanding, no_std, boot-stage, kernel-driver, MCU and simulator profiles have distinct startup, panic, allocator, threading and I/O contracts.

## Proposed source surface

The following illustrates where the language is heading. It is not claimed to compile with the current parser or runtime.

~~~reaper
device gpio0 : MmioRegion<0x48000000, 0x400>
    register mode   : u32 at 0x00 read_write
    register input  : u32 at 0x10 read_only
    register output : u32 at 0x14 write_one_to_set

craft set_pin(pin: u5, enabled: bool) -> Result<(), DeviceError>
    effect mmio.write
{
    let mask: u32 = 1u32 << pin
    if enabled {
        gpio0.output.write_one(mask)?
    } else {
        gpio0.output.clear(mask)?
    }
    yield Ok(())
}
~~~

The compiler must reject a register whose address, width, access policy or target mapping is invalid. The driver or platform adapter owns the actual mapping and performs the transaction.

## Current native system-runtime foundation

The [System runtime contract](SYSTEM_RUNTIME.md) adds a versioned registry for operations 111–130 and bounded C17 validators for cron expressions, dependency ordering, journal queues, ACPI tables, firmware signatures (via a caller-supplied verifier), tensor layouts, container policy, VM profiles, package manifests and target triples. Registry authorization is a preflight check only; all operation entries remain non-dispatchable until a reviewed host/OS adapter and execution tests exist.

## Current native MMIO foundation

The C API in include/reaper/hardware.h provides:

- MMIO region and register descriptor validation;
- 8/16/32/64-bit width checks, bounds and natural-alignment checks;
- read-only, write-only, read-write, write-one-to-clear and write-one-to-set access policies;
- explicit endian and memory-order metadata;
- capability checks before read/write callbacks;
- a host-supplied bus adapter, enabling deterministic fake-device tests.

The Linux UIO backend in include/reaper/hardware_uio.h and src/hardware_uio.c now supplies a physical MMIO bus for a reviewed UIO map. It verifies the /dev/uioN character-device identity against sysfs, pins the expected physical base and size, bounds every access, honours the selected read/write grant and applies target-specific I/O barriers. It never falls back to /dev/mem. See [Linux UIO physical MMIO backend](LINUX_UIO_HARDWARE_BACKEND.md).

The backend does **not** flash firmware, speak SWD/JTAG, enumerate CMSIS-DAP/J-Link/ST-Link probes, register interrupts, allocate/synchronize DMA memory or enforce a cryptographic per-project broker. The kernel UIO driver owns the physical mapping and memory attributes; OS device-node permissions remain the effective privilege boundary. W1C/W1S writes are passed as explicit values; clients must not implement them as an implicit read-modify-write sequence.

## Current native hardware graph planner

The native C17 hardware graph planner is implemented in:

- include/reaper/hw_graph.h
- src/hw_graph.c
- tests/test_hw_graph.c

It validates a bounded dependency DAG and emits an advisory plan assigning nodes to CPU/GPU queue lanes using caller-supplied throughput and memory profiles. It reports estimated timing and cross-backend synchronization edges. The current limits are 256 nodes and 32 queues per backend; memory reservations are conservatively summed for the whole graph.

This is a planning API only. It does not enumerate devices, validate telemetry provenance, map physical memory, allocate DMA buffers, submit GPU work, register interrupts, install drivers or perform privileged operations. The caller-supplied rates determine the estimate, and the greedy queue policy is not a globally optimal scheduler. Real execution requires a separate trusted platform adapter, versioned DABI64 contract, capability grants, device-loss handling and hardware-in-the-loop qualification.

## Reaper Studio: hardware workbench direction

The Studio roadmap is centered on a target workspace, not decorative widgets:

- target selector and immutable build profile (triple, ABI, CPU features, memory regions and linker script);
- project and source explorer with device/board manifests;
- compiler diagnostics linked to source, types, capabilities and target constraints;
- HIR/MIR/CFG and ownership/effect visualizers;
- register-map editor with address, width, reset value, access policy and bitfield inspection;
- memory-map view for Flash, SRAM, ROM, MMIO and reserved regions;
- generated C/assembly/object inspector and linker-map report;
- stack/heap/section budget checks and reproducible build fingerprints;
- QEMU or vendor simulator launch profiles, with hardware flashing disabled until an explicit reviewed adapter exists;
- debugger panels for registers, breakpoints, memory regions and interrupt traces when the selected target/debug probe supports them;
- permission prompts for hardware access and a persistent audit trail of privileged actions.

The UI must label every feature as available, experimental, adapter-dependent or planned. A generic simulator is not evidence of physical-board support.

## Migration and acceptance gates

### Gate A — contract foundation

- Keep the Python runtime and current .rpr behavior as compatibility oracle.
- Version the native IR and add typed integer, pointer, aggregate, load/store and call contracts.
- Expand the native parser from expression-only to declarations, blocks and functions.
- Add the checked MMIO descriptor API and fake-bus tests.
- Add differential fixtures so a native implementation must match the Python semantics where both support a construct.

### Gate B — systems semantics

- Implement static types, target-aware layouts, ownership/borrowing, deterministic drops and effect checking.
- Define ABI rules for C interop, calling conventions, struct layout, symbol visibility and unwind/panic behavior.
- Add explicit unsafe boundaries and audited capabilities; no default raw-pointer or physical-memory access.

### Gate C — real native backend

- Compile a useful subset to target objects and executables for x86_64 and AArch64, then selected MCU targets.
- Add target triples, compiler/linker discovery, toolchain pinning, linker-script validation and reproducible builds.
- Verify code generation with unit tests, differential execution, fuzzing, disassembly inspection and benchmark baselines.
- Do not call the language self-hosting until its compiler is built and tested from Reaper source.

### Gate D — hardware qualification

- Implement OS/driver-backed MMIO mappings, interrupt service registration and DMA allocation/synchronization per platform.
- Validate with emulators, hardware-in-the-loop tests and physical boards from an explicit support matrix.
- Require driver signing, privilege separation, rollback and vendor/architecture verification for any driver installation workflow.
- Keep device support read-only by default until an explicit user action authorizes a mutation.

### Gate E — Studio and distribution

- Align CLI, LSP, DAP, build engine and Studio on one versioned compiler service.
- Package Windows, Linux and macOS Studio builds when their native UI and debugger paths pass CI.
- Publish target support, maturity, benchmark methodology, security boundaries and reproducible release artifacts.

## Positioning and message

**Primary line:** Reaper — the systems language and hardware workbench.

**Supporting message:** Write close to the machine. Keep memory, effects and device access explicit. Inspect every compiler stage. Build for the host, firmware and platform targets through a verifiable toolchain.

**Who it serves:** embedded and firmware developers, systems programmers, driver/platform engineers, compiler researchers and educators.

**What can be claimed now:** an experimental native AOT scalar compiler, a C17 front-end/IR slice, QCS hardware parser, MCU profile/linker tooling and a Windows Studio foundation.

**What cannot be claimed yet:** a complete Rust/C++-class systems language, a self-hosted compiler, direct machine-code backend, general-purpose hardware execution, production MMIO/IRQ/DMA runtime, signed driver suite or complete hardware IDE.

## Release policy

Use three separate labels:

- **Available:** implemented, tested and callable through a stable interface.
- **Experimental:** implemented with limited scope or host-specific constraints.
- **Planned:** a design or roadmap entry without executable support.

A capability enters marketing copy as available only after its contract, implementation, tests and supported-target evidence are published together.


## DAK system-service boundary

The downstream DAK integration is specified separately in [DAK_SYSTEM_SERVICE_CONTRACTS.md](DAK_SYSTEM_SERVICE_CONTRACTS.md), with a machine-readable registry at [language/dak_system_services.v1.json](../language/dak_system_services.v1.json). These are host-call contracts only: they do not add callable functions to the current Reaper runtime. DAK owns the kernel, HAL, driver and service implementations; Reaper owns versioned types, effects, capabilities and ABI validation. Keep user-mode orchestration separate from privileged kernel adapters, and keep Linux-specific mechanisms behind optional target backends.


## Hardware Workspace v1 — implemented Reaper contracts

The Reaper-native contract module is `selfhost/hardware_workspace.rpr`; its versioned data shapes, checks and evidence boundaries are documented in [HARDWARE_WORKSPACE_V1.md](HARDWARE_WORKSPACE_V1.md). The new conformance fixture executes the contracts with the reference runtime and checks valid and rejected project descriptions. This adds executable validation for target/triple/ABI tuples, typed peripheral registers, region/section layout, resource budgets, annotated inspection IR, shell-free simulator plans, captured debugger data, and project authorization preflight.

This is not a claim of live device access or completed compiler backends. The Reaper-source policy module does not itself perform physical mapping. A separate Linux native C transport now provides bounded UIO-backed MMIO for reviewed UIO_MEM_PHYS kernel drivers; see [Linux UIO physical MMIO backend](LINUX_UIO_HARDWARE_BACKEND.md). The UIO sysfs ABI does not expose map memory type, so the selected kernel driver must be audited before use. This does not add MCU probe programming, firmware flashing, interrupts or DMA. QEMU plans are not launched, snapshots are supplied by adapters, and the host OS/driver remains the actual privilege authority.
