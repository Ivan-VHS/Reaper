# Reaper Duck System Language Profile v1

**Contract:** `reaper.dak-system-profile/v1`  
**Status:** proposed system-language profile; grammar and compiler support are not yet shipped  
**Owner:** Reaper  
**Target:** Duck kernel policy, system services, process contracts, security, storage, networking, graphics, audio admission and application orchestration  
**Compatibility:** extends the direction of Semantic Core v1 without silently changing it

## 1. Purpose and authority

Reaper is the authoritative language for expressing what Duck is allowed to do, why an operation is admitted, which invariants must hold, and how system components coordinate. It must express system policy at a level that can be statically checked and lowered into verified IR.

Reaper does not directly manipulate page tables, interrupt controllers, device registers, DMA engines, physical memory or privileged CPU state. Those mechanisms belong to the Pytyliki native boundary. A successful Reaper policy result is a necessary admission decision, never proof that the native mechanism has safely completed the operation.

The profile is additive. The existing Semantic Core v1 remains authoritative for its currently implemented source slice. New declarations in this document are proposed until grammar, type checking, lowering, VM/backend behavior, diagnostics, fixtures and CI all exist. A catalog entry or example is not executable syntax.

## 2. Design laws

1. **One semantic authority.** Reaper defines source meaning, types, effects, imports, evaluation order and control flow. A backend may not reinterpret them.
2. **Policy is not privilege.** Reaper can request and authorize a bounded action; only the native kernel can validate and perform the privileged action.
3. **Explicit authority.** No ambient filesystem, network, device, clock, process or memory authority is available to a module.
4. **Bounded execution.** Kernel-facing code declares limits for memory, iterations, queue depth, output, time and concurrency.
5. **Deterministic decisions.** Given the same versioned inputs and evidence, policy evaluation produces the same decision and diagnostic.
6. **Typed boundaries.** Addresses, sizes, time, handles, device identities and capabilities are not interchangeable integers.
7. **Fail closed.** Missing, stale, malformed or unsupported evidence cannot become an allow decision.
8. **Evidence before status.** A feature is implemented only when source, tests, native behavior and target evidence demonstrate it.

## 3. Duck execution profiles

A module declares exactly one primary execution profile. Imported modules may expose narrower effects but may not widen the caller's authority.

| Profile | Purpose | Allowed behavior | Forbidden behavior |
|---|---|---|---|
| boot_policy | Validate boot descriptors and phase transitions | Pure checks, bounded records, boot capability requests | Allocation without a declared static arena, device writes |
| kernel_policy | Memory, process, scheduler and interrupt policy | Pure decisions, typed handles, bounded state transitions | Direct privileged operations, unbounded loops |
| service | User-space service orchestration | IPC, clock, filesystem and service requests through capabilities | Raw physical addresses, direct MMIO |
| desktop | Window, input, accessibility and application policy | UI events, bounded graphics/audio requests | Kernel-owned memory mutation |
| offline_worker | Reproducible batch work | Bounded buffers, deterministic scheduling and results | Unbounded background work |
| audit | Read-only inspection and evidence validation | Read-only inventory and provenance checks | Mutating operations |

The profile is a semantic constraint, not a promise that the runtime or backend already supports every row.

## 4. Type system required for Duck

### 4.1 Fixed-width and dimensional values

The system profile requires explicit fixed-width integer types: U8, U16, U32, U64, I8, I16, I32 and I64. Target-sized integers may be used internally only when target width is part of the type identity. They must not cross a stable ABI or serialized boundary.

Dimensioned types include:

- Bytes, Pages, Frames, Elements and QueueSlots;
- Nanoseconds, Ticks, Deadline and Duration;
- Hertz, SamplesPerSecond and FramesPerSecond;
- CpuId, NumaNodeId, ProcessId, ThreadId and DeviceId;
- PhysicalAddress, KernelVirtualAddress and UserVirtualAddress;
- PagePermissions, CachePolicy and MemoryOrder.

Conversions between dimensions require an explicit checked operation. Adding a byte count to an address, comparing ticks from different clock domains, or treating a sample count as a byte count is a type error.

### 4.2 Address-space types

Physical and virtual addresses are distinct nominal types. Kernel and user virtual addresses are distinct types. A page-table operation accepts only a page-aligned address of the correct address-space type and a frame handle carrying the required ownership state.

A numeric cast does not create a valid mapping, a valid frame, or a device capability. Address arithmetic returns a checked result and rejects overflow, wraparound, non-canonical addresses and ranges crossing an authority boundary.

### 4.3 Handles and capabilities

A resource handle is typed by both resource kind and permitted operations. Conceptually:

~~~text
Handle<Process, Inspect>
Handle<PageTable, MapUser>
Handle<Device, ReadStatus>
Handle<Queue, Send>
Capability<Filesystem, Read>
Capability<Network, Connect>
~~~

Capability values are unforgeable runtime authorities. They are affine: they cannot be duplicated implicitly, and transfer or attenuation is explicit. A child process receives a subset of the parent's rights. Unknown rights and unknown capability bits are rejected.

A descriptor that merely names a device, path or process is not a capability.

### 4.4 Sum types and error values

The profile requires explicit Option<T> and Result<T, E> values for absent and failed outcomes. Errors are typed and preserve origin, operation, source span and failure class.

Kernel-facing modules must not use implicit exceptions as normal control flow. Fatal faults, recoverable errors, cancellation and resource exhaustion remain distinguishable. An unsupported operation must not be converted to a successful default value.

### 4.5 Ownership and regions

Borrowed views carry a region/lifetime identity. A view cannot outlive its owner. A pinned DMA buffer cannot be freed, resized or remapped until the native DMA completion token is consumed. A user buffer cannot be trusted merely because its descriptor was validated earlier; the kernel revalidates it at the syscall boundary.

No implicit clone is permitted for process handles, device authority, writable mappings, queue ownership or DMA ownership.

## 5. Effect and capability system

Every externally observable operation has a declared effect. The minimum effect vocabulary is:

| Effect | Meaning |
|---|---|
| alloc | Acquire memory from a named bounded region |
| ipc | Send, receive or wait on a message endpoint |
| process | Request process lifecycle operations |
| schedule | Submit or change a scheduling request |
| filesystem | Perform a capability-scoped filesystem operation |
| network | Request a bounded network operation |
| clock | Read or subscribe to an identified clock |
| device.read | Read validated device state through a native service |
| device.control | Request a capability-gated device action |
| graphics | Submit a bounded graphics or presentation request |
| audio | Submit an audio graph or render request |
| audit | Read and validate evidence |
| unsafe.native | Reserved to audited native bindings; unavailable to ordinary Reaper modules |

Effects are sets, not descriptive comments. An effect may propagate through a call graph. A function that calls an IPC operation cannot be classified as pure. A module may only request effects granted to its execution profile and capabilities.

Proposed declaration surface:

~~~text
craft request_page_mapping(...)
  requires capability<MemoryMap>
  effects { alloc, process }
  budget { bytes: 4096, steps: 32 }
~~~

The exact syntax is not frozen. The semantic requirement is that effects and budgets are machine-checkable and survive lowering into IR metadata.

### 5.1 Context restrictions

- Interrupt policy is pure and bounded. It cannot wait, allocate from a general heap, perform filesystem/network work or invoke a blocking service.
- Boot policy operates only on declared boot descriptors and a static bootstrap region.
- Scheduler policy computes an admission/selection result; context switching is a Pytyliki mechanism.
- Driver policy describes resource ownership and permission; register access is a Pytyliki operation.
- User-space service policy uses handles and IPC, never physical addresses.

## 6. Contracts and invariants

A Duck contract has:

- preconditions over validated inputs and capability rights;
- postconditions over the returned state or decision;
- invariants over persistent state;
- resource ceilings;
- failure and cancellation routes;
- provenance identifying contract version and source.

Invariants must be pure, deterministic and side-effect free. They cannot be satisfied by mutating the state they are checking.

Examples of required properties:

- a mapped page is aligned, belongs to the expected address space and has no permission escalation;
- a queue never exceeds its declared capacity;
- a child capability set is a subset of the parent set;
- a scheduler never admits work beyond its resource budget;
- a service restart count never exceeds its finite restart budget;
- a stale handle cannot address a newly reused object;
- an audio request cannot exceed the admitted frame, period or memory limits.

## 7. Determinism, time and concurrency

Time values carry a clock-domain identity. Monotonic deadlines cannot be compared with wall-clock timestamps without an explicit conversion policy. Arithmetic is checked and overflow is an error.

Deterministic selection requires a total tie-break order. For example, scheduler policy may order by priority, deadline, enqueue sequence and stable task identity. It must not depend on hash-map iteration order or an unspecified host scheduling order.

Queues declare capacity, ordering, ownership, backpressure and cancellation semantics. A bounded FIFO queue is not interchangeable with a lossy telemetry ring or a priority queue. Lock-free claims require a separately verified memory-order model; the language profile must not infer lock freedom from syntax.

## 8. Compiler and IR obligations

The target compiler pipeline is:

~~~text
.rpr
 -> lexer / parser
 -> canonical AST with source spans
 -> name and module resolution
 -> type, ownership and effect analysis
 -> typed HIR
 -> control-flow MIR / reaper.ir.v1
 -> verifier
 -> optimization with proof-preserving rules
 -> target lowering
 -> conformance-checked execution
~~~

IR must preserve:

- source identity and exact spans;
- nominal types and units;
- address spaces and ownership state;
- effects and capabilities;
- preconditions, postconditions and invariant references;
- resource budgets and bounded-loop evidence;
- failure routes and cancellation points;
- deterministic ordering constraints.

The verifier rejects malformed control-flow graphs, type mismatch, invalid dominance/use, unbounded resource requests, capability escalation, illegal effect calls, invalid address-space conversions and unsupported target operations.

An optimizer may remove a pure expression only when it is unobservable. It may not reorder effects, erase fault checks, merge distinct volatile device reads or widen a capability.

## 9. Native interface to Pytyliki

Reaper emits a versioned, verified request. Pytyliki validates the schema, target, size, capability mask, resource budget and verifier certificate before it accepts the request.

Raw .rpr parsing is forbidden inside Pytyliki. The Reaper frontend owns all source-language parsing and semantics.

The future Reaper-to-Pytyliki execution interface must be separately versioned. It must not silently reuse:

- pytyliki.c-abi.v1 metric operations;
- pytyliki.diagnostics-abi.v1;
- reaper.dabi64.desktop.v1 Desktop Host messages;
- any host-only adapter as a privileged kernel ABI.

The bridge must define fixed widths, alignment, byte order, version negotiation, ownership, lifetime, error mapping and maximum request size. C structure layout is not a cross-process wire format.

## 10. Illustrative Duck policy surface

The following is a design sketch, not executable v1 syntax:

~~~text
module dak.scheduler.policy

policy scheduler.admission.v1 {
  input task: TaskDescriptor
  input machine: CpuTopology
  input budget: SchedulerBudget

  require task.identity.is_valid
  require task.memory <= budget.memory_per_task
  require task.affinity ⊆ machine.online_cpus

  decide admit(task)
    by priority
    then deadline
    then enqueue_sequence
    then stable_task_id

  ensure admitted_count <= budget.max_ready_tasks
  ensure decision_is_deterministic
}
~~~

Its native counterpart is responsible for validating the actual process, mapping and scheduler state again at the mechanism boundary.

## 11. Duck subsystem ownership

| Duck subsystem | Reaper responsibility | Native responsibility |
|---|---|---|
| Boot | Validate boot phases and handoff policy | Entry, stack, descriptor tables and early physical memory |
| Memory | Mapping intent, permissions and allocation policy | Frame allocator, page tables, TLB and fault path |
| Process | Lifecycle, admission, limits and capability policy | Address spaces, context switch, syscall entry and teardown |
| Scheduler | Priority/deadline/queue decisions | Timer, run queues, CPU selection and context switch |
| IPC | Message schema, endpoint policy and bounds | Shared pages, queue storage, wakeups and isolation |
| Storage | Mount/access/snapshot policy | Block I/O, VFS mechanisms, filesystem drivers and journal |
| Network | Firewall, endpoint and service policy | NIC drivers, packet buffers and protocol mechanisms |
| Graphics | Window, frame and accessibility policy | Input, framebuffer, compositor and GPU submission |
| Audio | Format, period, graph and workload admission | Device backend, DMA, interrupt and real-time scheduling |
| Security | MAC and capability policy | Enforcement hooks, crypto primitives and secure boot chain |

## 12. Conformance and delivery gates

Every feature requires positive and negative fixtures. The corpus must include:

- overflow, underflow, alignment and address-range failures;
- invalid and stale handles;
- capability forgery and escalation attempts;
- illegal effect calls for each execution profile;
- use-after-region and ownership transfer failures;
- unbounded loops and budgets exceeded;
- nondeterministic tie cases;
- malformed and version-mismatched IR;
- backend parity for every advertised feature.

A feature moves through: specified → parsed → typed → lowered → verified → implemented → backend-conformant → target-verified. Documentation alone cannot advance the status.

## 13. Compatibility and versioning

Semantic Core v1 is not rewritten to match this proposal. The system profile is a separately versioned feature set. Any syntax or semantic addition requires a grammar/profile revision, machine-readable contract, diagnostics, positive and negative fixtures, migration notes and backend evidence.

The default policy is strict rejection of unsupported constructs. No silent fallback to a weaker type, broader effect, permissive permission or unbounded behavior is allowed.

## 14. Current status

This document specifies the Duck-oriented Reaper profile. It does not claim that the complete type/effect system, ownership analysis, target ABI or privileged Duck runtime is currently implemented. Existing Reaper policy contracts remain reference decisions until native enforcement exists.




## 15. Proposed Duck profile grammar

This grammar is an extension proposal, not part of the currently accepted Reaper grammar or Semantic Core v1. It must receive a separate grammar/profile version before implementation.

~~~ebnf
DakModule         = moduleDecl, { profileDecl } ;
moduleDecl        = "module", qualifiedName ;
profileDecl       = targetDecl | policyDecl ;

targetDecl        = "target", qualifiedName, "{", { targetField }, "}" ;
targetField       = "architecture", identifier
                  | "abi", identifier
                  | "runtime", identifier
                  | "features", "{", identifier, { ",", identifier }, "}" ;

policyDecl        = "policy", qualifiedName, "{", { policyItem }, "}" ;
policyItem        = inputDecl
                  | requireClause
                  | decisionClause
                  | ensureClause
                  | effectClause
                  | budgetClause ;

inputDecl         = "input", identifier, ":", typeExpr ;
requireClause     = "require", expression ;
decisionClause   = "decide", identifier, "(", [ argumentList ], ")",
                    [ "by", expression, { "then", expression } ] ;
ensureClause      = "ensure", expression ;
effectClause      = "effects", "{", effectName, { ",", effectName }, "}" ;
budgetClause      = "budget", "{", budgetField, { ",", budgetField }, "}" ;

budgetField       = identifier, ":", expression ;
effectName        = identifier, { ".", identifier } ;
typeExpr          = qualifiedName, [ "<", typeExpr, { ",", typeExpr }, ">" ] ;
qualifiedName     = identifier, { ".", identifier } ;
argumentList      = expression, { ",", expression } ;
~~~

A real grammar file must use the repository's exact EBNF conventions and lexical rules. The grammar above is a shape contract, not a parser-ready replacement.

Required grammar rules:

- Every policy has one stable qualified identity and version.
- Target declarations are immutable within a compilation unit.
- Effects and budgets are syntactic declarations, not comments.
- A missing budget is an error for a kernel-facing operation.
- ensure expressions are pure and cannot mutate the state they inspect.
- Unknown policy fields, effects and target features are rejected unless an explicit extension namespace is declared.
- Source spans are preserved for every declaration and expression.

## 16. Duck build graph and bootstrap semantics

The Reaper build profile describes what is built and which contracts must hold. It does not execute host shell strings or become a privileged linker.

A build unit records:

- source module identities and content digests;
- target profile and ABI version;
- declared dependencies and their exact versions/digests;
- compiler and verifier identities;
- code-generation feature set;
- object format, relocation model and section policy;
- linker layout identity and entry symbol;
- stack, memory and image-size ceilings;
- post-link validators and required test suites;
- artifact digest and provenance chain.

The build graph is acyclic. Dependencies are resolved from pinned inputs; ambient include paths, environment-dependent module lookup and implicit network fetches are forbidden in release mode. A changed source digest invalidates dependent outputs.

Reaper owns the dependency/build policy and records the desired image composition. Pytyliki owns the native target implementation, target-specific code emission, relocation handling, ABI checks and native mechanism tests. The image assembly process consumes verified outputs and pinned external boot inputs. A Ventu module may produce user-space audio assets or a declared service payload; it cannot contribute kernel code or privileged entry points.

The bootstrap chain must be explicit:

1. trusted external boot input and pinned compiler/toolchain;
2. native Pytyliki bootstrap target;
3. Reaper frontend and verifier for the supported source subset;
4. verified Reaper IR and native backend;
5. reproducible Duck kernel/service artifacts;
6. image assembly, digest/provenance recording and QEMU boot verification.

Self-hosting is a later evidence milestone, not a synonym for a source compiler written in Reaper. It requires a reproducible stage-0/stage-1 comparison and semantic conformance across the bootstrap boundary.

Build manifests may describe commands as typed tool invocations, but arbitrary command strings are not executable authority. The build engine accepts only registered tool identities, fixed argument schemas, explicit input/output handles and resource budgets.
