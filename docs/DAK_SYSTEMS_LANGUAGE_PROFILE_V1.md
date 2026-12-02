# Reaper DAK Systems Language Profile v1

**Profile:** `reaper.target.dak-systems/v1`  
**Status:** specified target profile; not part of the implemented .rpr grammar or Semantic Core v1  
**Authority:** Reaper Semantic Core v1 remains normative for currently executable language behavior

## 1. Purpose

The DAK profile extends Reaper's design toward kernel, firmware-adjacent and system-service work without pretending that reserved words are executable syntax. It specifies the semantic obligations that must be implemented before Reaper source can safely describe privileged operations.

Reaper remains the sole authority for source meaning, type checking, effects, resource requests, system policy and orchestration. Native execution and privilege remain outside the language: DAK/Pytyliki must revalidate every operation.

## 2. Compatibility rule

The current `.rpr` grammar, evaluation order, binding rules, diagnostics and Semantic Core v1 are unchanged by this profile. Tokens such as `unsafe`, `region`, `raw`, `async`, `extern`, `defer`, `struct`, `enum` and `type` are not promoted to valid syntax by this document.

This document uses schematic type and signature notation only. Examples are design notation, not accepted Reaper source. An implementation must not ship a parser branch or backend behavior until the corresponding grammar and machine-readable semantic version are reviewed with conformance tests.

## 3. Target identity

A DAK compilation unit must bind to an immutable target profile:

| Field | Required meaning |
|---|---|
| Target triple | Architecture, vendor-neutral CPU family, OS and ABI |
| Architecture | x86-64 primary; Elbrus as a separate compatibility profile |
| ABI | Explicit DABI64 revision; no host ABI inference |
| Pointer width | 64-bit only where the target profile says so |
| Endianness | Explicit per target; never inferred from the host compiler |
| Calling convention | Kernel, syscall, interrupt, native and user ABI are distinct |
| Code model | Kernel/user address model, relocation model and section policy |
| Stack | Per-function and per-interrupt stack budgets |
| CPU features | Target baseline plus separately gated optional features |
| Runtime | Freestanding/kernel, user service, host tooling or VM; never implicit |

Cross-compilation must be independent of the machine running the compiler. A developer workstation's available instructions are not automatically available to DAK.

## 4. System type model

The semantic type system must distinguish ordinary integers from system identities:

| Type family | Required semantics |
|---|---|
| `u8…u128`, `i8…i128` | Exact width, signedness and overflow behavior |
| `usize`, `isize` | Target-width values; never serialized as stable ABI fields without an explicit width |
| `PhysAddr` | Physical address, opaque outside a trusted mapping backend |
| `VirtAddr<User>`, `VirtAddr<Kernel>` | Address-space-qualified virtual address |
| `FrameId`, `PageCount`, `PageOrder` | Frame identity and page quantities, not interchangeable integers |
| `ByteCount`, `DurationTicks`, `Deadline` | Unit-bearing quantities with checked conversions |
| `Mmio<RegisterBlock>` | Device mapping with width, alignment, access and ordering rules |
| `DmaBuffer<T, Direction>` | Affine resource with map/submit/complete/unmap lifecycle |
| `TaskHandle`, `ProcessHandle`, `DeviceHandle` | Opaque, revocable, generation-checked handles |
| `Result<T, E>`, `Option<T>` | Explicit failure and absence; no sentinel ambiguity |
| `Atomic<T, Order>` | Validated memory-order operations; separate from MMIO access |

No implicit cast is allowed between physical and virtual addresses, user and kernel addresses, pointers and integers, time units, bytes and pages, or device registers and ordinary memory.

Every arithmetic operation affecting an address, length, offset, frame count or deadline must have defined overflow behavior. The system profile requires checked arithmetic or an explicitly verified wrapping operation; arbitrary-precision host behavior is not a valid kernel substitute.

## 5. Ownership and lifetime model

The DAK profile requires affine ownership for resources that must be released exactly once:

- physical frames and virtual mappings;
- DMA buffers and IOMMU mappings;
- interrupt registrations and deferred-work tokens;
- locks, wait registrations and scheduler reservations;
- process, thread, service, device and IPC handles;
- file, socket and GPU resource handles.

A resource transition consumes the previous state and returns the next state or a typed error. Invalid transitions must be unrepresentable in verified IR where possible and rejected by the native boundary in all cases.

Borrow rules must prevent:
- mutable aliasing of a live mapping or buffer;
- use after release or unmap;
- DMA submission after buffer ownership has returned to the caller;
- destruction while an IRQ or deferred callback can still reference the resource;
- lock or wait handles escaping their protected scope.

Destruction order is deterministic. Kernel and interrupt contexts do not depend on an implicit host-language destructor runtime.

## 6. Effects and capabilities

Effects describe what a function may do. Capabilities describe which authority it must receive. They are related but not interchangeable.

Required effect classes:

| Effect | Meaning | Typical owner |
|---|---|---|
| `alloc` | Acquire bounded memory | Pytyliki allocator |
| `mem.map` / `mem.protect` | Change address-space mappings | Kernel memory subsystem |
| `io.port` / `io.mmio` | Device register access | Target backend and driver |
| `irq.register` / `irq.ack` | Interrupt lifecycle | Interrupt subsystem |
| `dma.map` / `dma.submit` | Device memory transfer | DMA/IOMMU subsystem |
| `clock.read` / `clock.program` | Clock access or reconfiguration | Timer/platform service |
| `sched.yield` / `sched.control` | Scheduling interaction | Scheduler |
| `process.create` / `process.signal` | Process lifecycle | Process subsystem |
| `ipc.send` / `ipc.wait` | Inter-process communication | IPC subsystem |
| `fs.read` / `fs.write` | Storage operation | VFS and storage services |
| `net.send` / `net.listen` | Network operation | Network stack |
| `gpu.submit` / `gpu.present` | Graphics execution | Graphics service/driver |
| `audio.process` | Bounded audio processing | AudioSubsys/Ventu |
| `unsafe` | Operation not statically proven safe | Explicit trusted boundary only |

A function's effect set must be closed and visible in typed IR. Effects are not granted by imports, names, comments or successful compilation. Capabilities are opaque, revocable and attenuable; the kernel validates them at the point of use.

The profile forbids ambient filesystem, network, process, physical-memory, port-I/O and device authority.

## 7. Interrupt and real-time profile

Interrupt-safe and hard real-time functions require a distinct execution profile. The verifier must reject unbounded allocation, blocking calls, filesystem/network operations, unbounded recursion, unbounded loops and lock acquisition with unproven wait behavior.

An interrupt entry contract must declare:
- exact target vector and privilege transition;
- stack/IST selection and maximum stack use;
- permitted register clobbers and preserved machine state;
- reentrancy and nesting policy;
- acknowledgement owner and ordering;
- bounded top-half work and the deferred-work handoff;
- permitted atomics and memory-order operations.

The profile does not assume that a language annotation installs an IDT gate. Only the native platform backend can install and verify an interrupt entry.

## 8. Scheduler, process and service semantics

Reaper describes policy, not the machine context switch. The profile must make the following values explicit in descriptors:

- task class, priority, deadline and execution budget;
- affinity request and allowed CPU feature set;
- process state and valid state transitions;
- resource limits and accounting units;
- capability set and inheritance/attenuation rule;
- service dependencies, restart policy and shutdown deadline;
- IPC message identity, maximum size, queue capacity and backpressure behavior.

A policy decision returns a typed decision and reason. The kernel may reject it when current state, ownership, capability or resource accounting differs from the snapshot used during policy evaluation.

## 9. Compiler and IR obligations

DAK system compilation must use a versioned, source-mapped pipeline:

```text
UTF-8 source
 -> tokens with byte spans
 -> parsed AST
 -> resolved typed AST
 -> HIR
 -> MIR/CFG
 -> ownership + effect verification
 -> target lowering
 -> native object and ABI metadata
```

The cross-backend IR must encode:
- stable source identity and half-open UTF-8 byte spans;
- stable binding and type identities;
- explicit control-flow terminators and join arguments;
- memory regions, alignment and aliasing facts;
- ownership moves, borrows and deterministic releases;
- effects and required capabilities;
- checked arithmetic and explicit traps/results;
- atomic ordering and target features;
- calling convention, ABI version and relocation requirements.

Every optimizer pass declares its preconditions and postconditions. The verifier runs before and after transformations and before code generation. No optimizer may erase a side effect, capability check, memory barrier, error path or observable evaluation order.

Production DAK builds must not rely on the experimental C17 emission path as the final compiler backend. The target is direct verified native lowering or an explicitly bounded Reaper VM profile. The retained Python tree-walk runtime remains a compatibility/differential oracle only.

## 10. Foreign/native boundary

The Reaper-to-Pytyliki boundary is a versioned DABI64 contract, not arbitrary FFI:

- integer widths, alignment and calling convention are explicit;
- pointers are replaced by bounded spans or opaque handles wherever practical;
- caller-owned buffers declare capacity and valid length separately;
- native functions return stable status codes and typed output records;
- interface version is checked before the first call;
- unknown versions fail closed;
- resource ownership is transferred only by an explicit state transition;
- kernel entry performs independent bounds and capability validation.

Reaper must not parse Pytyliki private C structs or infer hardware state from a contract name. Pytyliki must not reinterpret Reaper syntax or invent a second semantic authority.

## 11. Conformance program

The DAK profile needs its own fixture families in addition to the existing Semantic Core corpus:

1. target/layout and integer overflow;
2. address-space separation and checked range arithmetic;
3. ownership moves, borrows and release order;
4. effect inference and denied undeclared effects;
5. capability attenuation and revocation;
6. MMIO width/alignment/order validation;
7. DMA lifecycle and ownership transfer;
8. interrupt stack/effect restrictions;
9. scheduler state transitions and budget exhaustion;
10. syscall/IPC ABI layouts and malformed input;
11. IR verification before/after optimization;
12. backend differential execution for the declared supported subset.

Each family must include valid, invalid, boundary and adversarial cases. A reserved token, schema or design document is not a passing fixture.

## 12. Acceptance gates

| Gate | Required deliverable | State |
|---|---|---|
| DAK target profile | Versioned target/ABI/resource manifest | Specified by this document |
| Type/effect semantics | Normative extension and machine-readable schema | Not implemented by this profile |
| Ownership verifier | Typed moves/borrows/drop invariants | Not implemented by this profile |
| Native DAK backend | Verified direct target lowering | Not implemented by this profile |
| ABI bridge | DABI64 layout and negative tests | Partial across existing independent contracts |
| DAK integration | Native caller plus kernel-side revalidation | Not implemented |

## 13. Change discipline

Do not change Semantic Core v1 to silently absorb this proposal. A future implementation must land as a separately versioned DAK systems profile, update grammar and semantic JSON only for accepted syntax, add conformance fixtures, update all claimed backends and document unsupported subsets.

The language remains honest when its syntax, semantics, compiler and runtime agree—and when every unsupported operation fails explicitly.
