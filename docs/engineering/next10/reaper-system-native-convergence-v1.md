# NEXT-10 — Reaper system-native convergence for DAK and Mora

**Task:** connect Reaper system semantics, verified native lowering, DABI64 host bindings, DAK providers, desktop state and the Reaper self-hosted toolchain.
**Branch:** `feat/reaper-system-native-convergence-v1`
**Baseline:** `main` at task start.
**Status:** integration plan and acceptance contract. This document does not claim that the proposed System Surface, provider registrations, live desktop state feed or self-hosting closure are implemented.

## Outcome

Deliver one end-to-end, capability-safe system programming path:

```text
Reaper source (.rpr)
  -> Semantic Core: types + effects + ownership
  -> System Surface frontend and typed declarations
  -> canonical Typed IR + verifier
  -> target/ABI-qualified native lowering
  -> DABI64 module/host binding
  -> DAK syscall and service adapters
  -> process / memory / filesystem / IPC providers
  -> versioned system-state broker
  -> Mora / Desktop / System Tray / notifications
```

The same Reaper-owned semantic contracts must be consumed by the compiler, runtime, standard library, IDE and system tools. Low-level OS mechanisms remain owned by DAK and the designated native-mechanism provider; the compiler must not simulate privileged work or silently substitute a host shell command.

## 1. Known baseline and status boundary

The following components already exist in the repositories. Their presence is not evidence that the complete path above works:

| Area | Existing source | Verified boundary / remaining gap |
|---|---|---|
| Semantic Core | `docs/REAPER_SEMANTIC_CORE_V1.md`, `language/semantic_core.v1.json` | Normative v1 baseline exists. System/resource typing, complete ownership/effect propagation and all-syntax conformance are not complete. |
| Reaper-authored type/effect contracts | `selfhost/type_system.rpr`, `selfhost/effects.rpr` | Validators exist, but the vocabularies differ between layers and do not yet describe the complete process/memory/filesystem/IPC surface. |
| Typed IR | `selfhost/typed_ir.rpr`, `selfhost/typed_lowering.rpr`, `include/reaper/typed_ir_v2.h`, `src/typed_ir_v2.c` | v1 and v2 foundations exist. System-operation production, shared source provenance, full verifier invariants and target consumers must be qualified together. |
| System Runtime | `include/reaper/system.h`, `src/system.c`, `src/system_bridge.c` | Native host-dispatch API exists. A complete Reaper source binding and target provider are separate gates. |
| DABI64 | `include/reaper/dabi64.h`, `src/dabi64.c` | Versioned value/module contract and validation shim exist. Dynamic loading, full compiler lowering and DAK operation coverage are not implied. |
| DAK integration contract | `docs/DAK_SYSTEM_SERVICES.md`, `docs/DAK_DABI64_HOST.md` | The system-service document labels executable Reaper bindings as not implemented. Its proposed declarations are not current executable syntax. |
| DAK native mechanisms | `native/kernel/src/duck_syscall.c`, `native/kernel/src/duck_vfs.c`, `native/ipc/ipc_bus.c`, `kernel/arch/x86_64/virtual_memory.c` | Syscall, VFS, IPC and virtual-memory mechanisms exist in bounded slices. Their composition as four live, capability-enforcing DABI64 providers is not established by source presence. |
| DAK service catalogue | `native/kernel/src/system_services.c` | A service ID is not a handler. The runtime exposes `native_handler_present`; missing providers must remain explicit as unavailable. |
| Mora and notifications | `desktop-native/src/mora_pulse.cpp`, `desktop-native/src/notification_center.cpp` | Native UI models exist. Mora Pulse currently describes host-preview telemetry and states that kernel telemetry/service bus are not attached. The notification model is not yet driven by the same authoritative state feed. |
| Self-hosting | `selfhost/`, `docs/REAPER_ONLY_SELF_HOSTING_V1_RU.md` | Reaper-authored compiler and VM slices exist. A reproducible, Python-free Stage 0 → Stage 1 → Stage 2 bootstrap proof is not complete. |

The detailed kernel-runtime/IPC work item in DAK, `docs/engineering/next10/reaper-kernel-runtime-ipc-v1.md`, must be reconciled with this task rather than duplicated. Its own status distinguishes implemented source from pending CI/boot evidence and explicitly does not claim a live Ring 3 process/IPC path.

## 2. Ownership and non-overlapping boundaries

| Owner | Owns | Must not absorb |
|---|---|---|
| **Reaper** | Language grammar and semantics, canonical system types, effect/ownership rules, System Surface declarations, Typed IR, verifier, optimization/lowering policy, standard-library bindings, diagnostics, compiler/runtime/IDE/tool logic | Kernel privilege, page tables, hardware drivers, scheduler implementation or OS authority |
| **DAK** | Kernel entry and syscall enforcement, authenticated task identity, capability ledger, process/address-space lifecycle, VFS, IPC endpoints/transport, service registry, native compositor/session services, system-state broker | Reaper grammar, type checker or language semantics |
| **Pytyliki / designated native-mechanism layer** | Bounded target-specific primitives, ABI-safe native mechanisms, memory/transport helpers where explicitly delegated | Reaper's language model or a second source-language frontend |
| **Mora / Desktop** | Native presentation and interaction over versioned state snapshots/events; user-issued commands through authorized service APIs | Independent copies of kernel/process/filesystem truth or direct privileged access |

Reaper owns the reusable host-call machinery and language-facing contracts. DAK owns actual OS-visible service identity, authorization and provider behavior. Keep these as separate, versioned layers.

## 3. Semantic Core: system types, effects and ownership

Introduce an additive Semantic Core successor; do not reinterpret existing v1 programs or silently broaden v1 effects.

### 3.1 System types

The normative system profile should define fixed-layout IDs and opaque handles for:

- process/thread identity and lifecycle: `ProcessId`, `ThreadId`, `ExitStatus`;
- memory: `AddressSpaceId`, `MemoryRegion`, `VirtualAddress`, `PhysicalAddress`, `MemoryPermissions`;
- filesystem: `FileHandle`, `DirectoryHandle`, `FileStat`, `Path`;
- IPC: `IpcEndpoint`, `IpcMessage`, `IpcSequence`;
- authority and execution: `Capability`, `Deadline`, `CancellationToken`;
- results and resource lifetime: `Result<T, E>`, `Option<T>`, explicit owned/borrowed resource forms.

A handle is opaque, host-issued and generation-qualified. Its owner, lifetime and permitted operations are checked by the provider. User-space code never constructs a valid kernel handle by guessing an integer. Physical addresses, virtual addresses, user pointers, kernel pointers, MMIO addresses and DMA addresses are distinct types; a numeric cast does not grant dereference authority.

### 3.2 Effects versus capabilities

Effects describe what an operation can observably do. Capabilities describe authority granted by the trusted host. They must never be treated as synonyms.

The versioned effect vocabulary must cover at least:

| Domain | Effects (illustrative canonical names) |
|---|---|
| Process | `process.inspect`, `process.spawn`, `process.wait`, `process.signal`, `process.exit` |
| Memory | `memory.alloc`, `memory.map`, `memory.unmap`, `memory.read`, `memory.write`, `memory.share` |
| Filesystem | `fs.stat`, `fs.open`, `fs.read`, `fs.write`, `fs.sync`, `fs.mount` |
| IPC | `ipc.endpoint.create`, `ipc.send`, `ipc.receive`, `ipc.grant`, `ipc.revoke` |
| Desktop | `desktop.output.read`, `desktop.surface.present`, `desktop.window.control`, `desktop.input.read` |
| Notifications | `notification.post`, `notification.read`, `notification.manage` |
| Shared runtime | `clock.read`, `sync.wait`, `sync.signal`, `alloc.heap`, `ffi.call`, `unsafe` |

This table defines the intended vocabulary, not parser support. Final names and operation/capability mapping must be frozen in one machine-readable registry before being accepted by the compiler. Do not keep divergent, manually maintained effect lists in the reference runtime, self-hosted type system, Typed IR and native backend.

### 3.3 Required semantic rules

- Effect inference is transitive over direct calls, imports and callbacks; declared effects must cover inferred effects.
- Capability requests are explicit and target/profile checked. Only the trusted host may grant or revoke them.
- An effect without a matching grant is rejected before dispatch; a grant does not make an undeclared effect legal.
- Ownership and borrow rules cover handle validity, mapping lifetime, buffer retention, asynchronous IPC and cleanup on every exit path.
- Resource operations carry bounded lengths, alignment, quotas, deadlines and cancellation behavior.
- Hosted, freestanding, kernel, driver and realtime profiles have distinct allowlists. No ambient filesystem, process, memory-map, device or desktop authority exists.
- Unknown operation IDs, unknown required schema versions and unsupported target combinations fail closed.

**Acceptance:** positive, negative and boundary fixtures exercise all new types/effects in Reaper-authored conformance sources. The v1 corpus remains unchanged and passes.

## 4. System Surface → Typed IR → verifier → native backend

System Surface becomes executable only when the full compiler path exists. Syntax highlighting, reserved words, JSON catalogues and standalone descriptor validators are not parser support.

### 4.1 Frontend

Add a versioned grammar profile and canonical AST nodes for system imports/declarations, typed operation calls, explicit effect declarations and capability requirements. Preserve source identity and half-open UTF-8 byte spans. Editor UTF-16 coordinates are projections, not the compiler's canonical offsets.

Do not copy proposed C-like snippets into runnable `.rpr` fixtures until the pinned Reaper parser accepts them.

### 4.2 Typed IR operation contract

Add a versioned system-call operation to the canonical Typed IR successor. Each node must preserve:

- stable operation ID and service-contract version;
- target triple, execution profile and ABI identity;
- fully resolved input/result/error type IDs and calling shape;
- declared/inferred effects and requested capability IDs;
- opaque handle provenance, ownership/borrow state and generation checks;
- bounded input/output lengths, alignment, deadline and cancellation semantics;
- source ID, byte span and diagnostic provenance.

TIR/HIR/MIR/LIR transitions must preserve effects, ownership, resource lifetime and source provenance. Do not lower a system call into a generic integer call or erase effect metadata in LIR.

### 4.3 Verifier gates

The verifier must reject, before any backend emission:

1. unknown operation/version or mismatched operation signature;
2. missing, broadened or inconsistent effect declarations;
3. missing/unsupported capability request for the selected target profile;
4. malformed, forged, stale or cross-process handles;
5. invalid pointer/address-space kind, range overflow, alignment or lifetime;
6. borrowed buffer escape, unbounded payload or invalid async retention;
7. illegal blocking/allocating operation in kernel, IRQ or realtime context;
8. ABI/calling-convention mismatch and unsupported result layout;
9. missing cleanup edge or invalid state transition on error/cancellation.

The same verifier implementation and corpus must gate reference execution, VM execution and every native consumer. Backend-specific restrictions remain additional gates, never weaker alternatives.

### 4.4 Native lowering

Keep target backends distinct. The existing x86-64 SysV ELF emitter is not a DAK DABI64 backend. Add DAK-specific lowering only after its ABI and operation schema are frozen. Unsupported system nodes must yield stable compiler diagnostics and no partial executable artifact; no shell, Python or generic FFI fallback is permitted.

**Acceptance:** each supported system operation has a Reaper source fixture → Typed IR golden → verifier positive/negative cases → target-specific generated object/call-frame test → execution against a mock host and, separately, the real DAK provider.

## 5. DABI64 and DAK host bindings

Do not collapse three distinct contracts into a single “syscall ABI”:

1. **DABI64 module ABI:** fixed-width value representation, module descriptor, invocation, allocation/release and error contract.
2. **Reaper System Runtime ABI:** stable operation catalogue, typed request/response shape and required capability for each operation.
3. **DAK syscall/service ABI:** kernel-owned caller identity, user-memory validation, syscall transport, service dispatch and provider-specific semantics.

The DABI64 bridge adapts the Reaper System Runtime operation to the DAK service boundary. It does not itself implement a syscall, grant authority or replace the kernel dispatcher.

### Host binding requirements

- Bind each operation to a stable ID, ABI major/minor, exact frame size and fixed-width wire schema.
- Build the authority context from kernel-owned current-task state. Never accept caller identity, privilege, capability mask or provider pointers from a user payload.
- Copy user data through validated user-copy helpers. Check the full address range, overflow, mapping, read/write permissions and address-space ownership before access.
- Validate every handle against owner, kind and generation. Reject stale handles, cross-process use and replayed sequence numbers.
- Map kernel errors into stable DABI64/System Runtime statuses without discarding failure detail or returning success for partial output.
- Bound allocations, arguments, message sizes, output lengths, queue depth, execution time and retained callbacks.
- Define cancellation, timeout, cleanup, callback reentrancy and shutdown semantics.
- Keep dynamic module loading disabled until trusted path selection, ABI validation, signature/publisher policy and loader tests pass.

**Acceptance:** ABI layout assertions and compatibility tests run on every supported 64-bit target; malformed frames, wrong version, oversized buffers, forged authority, stale handle, denied capability and provider failure are rejected before side effects.

## 6. Native DAK providers

Implement and register four independent providers behind the same versioned service boundary. DAK owns these implementations; Reaper owns typed declarations, effect/capability checks and binding generation.

| Provider | Required first production slice | Mandatory invariants |
|---|---|---|
| Process | inspect current process; spawn an approved child; wait and retrieve exit status | task identity from kernel state; structured argv (never implicit shell); lifecycle state machine; scoped signal/exit; resource limits; reap on failure |
| Memory | query address-space summary; allocate/map/unmap an owned region | checked arithmetic; page alignment; permissions; user/kernel separation; region overlap checks; pin/map lifetime; quotas; no raw physical-memory grant |
| Filesystem | stat/open/read/write/seek/close through an authorized root or directory handle | path traversal and symlink escape prevention; per-process handles; bounds; read-only mount behavior; atomic replace and documented sync durability |
| IPC | create endpoint; grant/revoke sender; send/receive bounded message; close/drain endpoint | endpoint owner; generation-qualified handle; sender authorization; sequence/FIFO policy; backpressure; no implicit queue growth; close with in-flight message semantics |

Do not mark a provider implemented because its operation IDs exist in a catalogue or a `.rpr` policy validator returns “allow”. The provider is implemented only when the kernel/service dispatch reaches a concrete native handler and integration tests exercise it.

### Provider qualification sequence

1. Reconcile the existing DAK Reaper/kernel/IPC task and identify the active boot source graph.
2. Add provider descriptor and operation table with explicit owner/version/capability metadata.
3. Test the adapter against a deterministic mock host.
4. Connect one read-only operation end to end before adding mutating operations.
5. Connect real syscall/user-copy path and kernel-owned identity.
6. Add lifecycle, cancellation, overflow, stale-handle and capability-denial tests.
7. Qualify the actual DAK boot image and user-mode call path in QEMU for the claimed target.
8. Publish a per-operation evidence record; keep unqualified catalogue entries unavailable.

A provider that is not connected must return `provider_unavailable`, not a plausible empty result.

## 7. One system state for Mora, Desktop, Tray and notifications

Create a DAK-owned, versioned System State service. It is the authoritative read model for desktop presentation; UI components do not maintain competing copies of OS truth.

### State protocol

Each snapshot/event carries at minimum:

- schema and version;
- boot/session identity and monotonically increasing sequence;
- source/provider identity and observation timestamp;
- field validity and freshness, including explicit `unavailable`/ `stale` values;
- bounded typed payload and change generation.

The state domains include process/service lifecycle, CPU/scheduler, virtual/physical memory, filesystem/storage, devices, power/session, desktop surfaces/workspaces and notification metadata. Each field is published only by its owning DAK provider. Host preview metrics must be labelled as host metrics and must never be presented as kernel/process truth.

Consumers receive an initial snapshot and then ordered deltas over an authorized IPC subscription. They detect sequence gaps, request resynchronization and ignore stale generations. Commands are separate from events: the UI requests an operation; DAK authorizes and executes it; the broker publishes the resulting state transition.

### Native consumers

- **Mora Desktop:** reads one snapshot model for system overview and application/session state.
- **System Tray / Quick Panel:** subscribes to the same sequence and derives compact indicators from the shared state.
- **System Center:** queries the same providers and displays availability, source and freshness rather than independently scraping host state.
- **Notification Center:** consumes the same event stream, persists entries with bounded retention/deduplication and acknowledges read state through the broker.
- **Trusted notifications:** origin, system priority and protected surfaces are derived from authenticated service identity, never from a user-controlled `system` boolean.

The current native Qt models can be adapted as presentation clients. Their host-preview mode must remain visibly separate from a connected DAK session. The current Reaper Mora browser-preview source is not proof of a native OS surface; production UI policy and behavior must be Reaper-authored and rendered by the native DAK desktop host, not depend on HTML/CSS/JavaScript application runtime.

**Acceptance:** one simulated and one real DAK event update Mora, tray and notifications with the same boot ID/sequence; dropped, duplicated, delayed and out-of-order events trigger deterministic recovery; unauthorized commands and forged notification origins are rejected.

## 8. Reaper-native compiler, runtime, IDE and system tools

Follow the accepted Reaper-only self-hosting decision. Reaper is the implementation language for its compiler, semantic passes, VM/runtime, standard library, CLI, REPL, formatter, linter, package manager, LSP/DAP, IDE language services, conformance runner and Reaper-authored system tools.

- Keep grammar, resolver, type/effect/ownership rules, IR, verifier, optimizer and language diagnostics in `.rpr`.
- Keep host-specific mechanisms behind the versioned ABI. DAK owns kernel providers; Pytyliki owns only explicitly delegated low-level native mechanisms.
- Do not introduce new Python compiler/runtime/IDE/test/build logic. Existing Python inventory is frozen for migration and removal only after Reaper-native parity; an old Python path is not an acceptable release fallback.
- C17/assembly may remain where a kernel, loader, ABI shim or bounded native mechanism genuinely requires it. They do not become a second implementation of Reaper language semantics.
- The IDE consumes the same canonical parser, semantic model, typed IR and diagnostics as batch compilation. Highlighting alone does not imply syntax or type support.
- Reaper-authored system tools call the same providers and capabilities as applications; they do not bypass System Surface or invoke arbitrary shell commands.

### Self-hosting proof

The release gate is a reproducible three-stage chain:

```text
trusted, integrity-checked Stage 0
  -> compiles the Reaper compiler/toolchain source
  -> Stage 1
  -> rebuilds the same source tree
  -> Stage 2
  -> deterministic artifact and conformance agreement
```

A release claim requires all of the following:

1. Stage 0 provenance, target, ABI, version and digest are recorded and validated on a clean checkout.
2. Stage 0 builds the Reaper-authored compiler, verifier, optimizer, VM, standard library, CLI, IDE services and conformance runner without Python.
3. Stage 1 rebuilds Stage 2 from the same pinned source, dependency lock and target profile.
4. Stage 1/Stage 2 compiler artifacts and canonical outputs agree byte-for-byte where deterministic, with a documented normalization only where the format requires it.
5. Both stages pass the same positive, negative, malformed, boundary, source-map, effect, ownership and target conformance corpus.
6. Native compile/runtime failures are surfaced; there is no silent fallback to the compatibility implementation.
7. The release receipt records commit SHA, Stage 0 digest, toolchain/target identity, outputs, tests and provenance.

Running `.rpr` files under a non-Reaper host is useful migration evidence, but it is not proof of self-hosting.

## 9. Execution order and exit gates

| Phase | Deliverable | Exit gate |
|---:|---|---|
| 0 | Cross-repository source/ownership inventory; reconcile existing DAK kernel-runtime/IPC work and all ABI registries | Active source graph, current tests, branch/CI evidence and single owner per contract are recorded |
| 1 | Semantic Core successor: system types, effect rows, ownership and capability model | Reaper-native semantic fixtures pass; v1 compatibility corpus is unchanged |
| 2 | System Surface grammar + Typed AST + system-call Typed IR + verifier + lowering | Every advertised operation is parsed, typed, verified and has a target-specific lowering or explicit diagnostic |
| 3 | DABI64/System Runtime/DAK syscall bridge | Real kernel-owned authority context; ABI and user-copy tests pass |
| 4 | Process, memory, filesystem and IPC providers | Four independently registered providers pass unit, negative, lifecycle and QEMU integration tests for the claimed target |
| 5 | DAK System State broker and Mora/Tray/Notification consumers | Shared snapshot/sequence contract, recovery and authorization tests pass |
| 6 | Reaper-native tooling migration and self-host closure | Python-free Stage 0 → Stage 1 → Stage 2 proof and full conformance receipt pass |

Phases may be developed in parallel only after their versioned interfaces are frozen. A phase cannot be promoted based on documentation, catalog entries, mocks, host-preview screenshots or source presence alone.

## 10. Completion definition

This task is complete only when:

- System types/effects are normative and used by the actual Reaper frontend and self-hosted semantic implementation.
- System Surface source produces canonical typed nodes and system-call IR; the verifier runs before every execution/lowering boundary.
- Native backend lowering and DABI64 bindings agree on target, layout, ownership, errors and operation version.
- DAK routes each advertised operation to a real provider with kernel-enforced identity, capabilities and resource bounds.
- Process, memory, filesystem and IPC providers pass target-qualified integration tests.
- Mora, Desktop, System Tray and notifications consume one authoritative DAK state snapshot/event stream.
- Compiler/runtime/IDE/system tools use Reaper-native implementations on the release path.
- The clean, reproducible Stage 0 → Stage 1 → Stage 2 proof is attached to the release.

Until then, status is reported per operation and target as `specified`, `partial`, `experimental`, `implemented`, `verified` or `blocked`, with evidence. Never collapse those states into a single “done” badge.
