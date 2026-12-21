# Reaper GPU Program and Talent Contract v1

**Canonical owner:** Reaper  
**System consumer:** DAK  
**Maturity:** reference-policy design. Existing hardware graph planning and Neural Systems v1 are narrower, separately qualified capabilities; this document does not claim a GPU execution backend.

## 1. Purpose and ownership

Reaper supplies the typed, deterministic description layer for DAK's GPU Talent Fabric. It validates GPU artifacts, composes an extensible talent graph, evaluates pre-program snapshots, produces bus/recovery decisions and validates neural optimization proposals.

DAK and its trusted native GPU provider retain authority over device enumeration, MMIO, DMA, interrupts, queue submission, reset, driver loading, physical bus operations and capability enforcement. Reaper returns a decision record; that record is not a capability and is not a hardware command.

This v1 adds no new source syntax. It uses the existing Reaper language and type/effect discipline. New grammar, intrinsic or native backend support requires a separate language/ABI proposal and conformance corpus.

## 2. GPU programming decode contract

The decode pipeline is represented as typed, provenance-preserving stages:

`source/artifact → format identity → bounded decode → typed IR metadata → resource/layout validation → dispatch plan`

A decoded artifact record binds schema, digest, source/build provenance, compiler and decoder versions, target architecture/ABI, format, shader stage, entry point, resource bindings, memory requirements, supported features and diagnostics.

Pure Reaper validators may check declared structure, ranges, offsets, alignments, compatibility and dependency metadata. They do not read a device, execute a shader, validate vendor signatures or decode undocumented firmware. Unknown opcodes, formats, extensions and fields fail closed; unsupported vendor-private data remains opaque.

## 3. Open-ended talent model

A **talent** is a typed composable capability description, not an authority grant. Its logical descriptor is:

`[talent_id, version, inputs, outputs, dependencies, backends, effects, resource_budget, evidence, maturity]`

The registry is extensible and has no artificial four-entry ceiling. A graph may combine any registered talents whose types and dependencies match. Each execution request still supplies explicit maximum node count, memory, transfer, queue-wait and step budgets; overflow and budget exhaustion are deterministic errors.

Talent classes include decode, validate, compile-plan, partition, place, memory-plan, transfer-plan, queue-plan, bus-inspect, telemetry-classify, checkpoint, recover, CPU-fallback and neural-optimize. Duplicate identities, cycles, missing dependencies, incompatible backend/effect requirements, stale evidence and untrusted provider claims are rejected.

A talent never creates a privilege. Effects such as `mmio`, `dma`, `irq`, `device_reset`, `driver_load`, `network` and `cloud_export` must be denied in pure Reaper policy and independently granted by DAK's native capability broker.

## 4. Pre-program part state

The pre-program snapshot is an immutable, generation-bound record of a target device/component before a queue or program is armed. It binds device identity, topology generation, driver/provider version, firmware evidence, ABI, memory/queue inventory, resource windows, IOMMU/DMA constraints, link state, trustworthy health evidence, artifact digest, requested effects and checkpoint/rollback reference.

The policy lifecycle is:

`unknown → discovered → identified → inspected → preflight_ready → staged → armed → active`

Transitions require a complete current snapshot and exact identity/generation matches. Missing fields remain unknown. Any reset, hot-unplug, link retrain, driver replacement or firmware change invalidates the snapshot and all plans derived from it. `armed` describes a validated dispatch waiting for DAK submission; it does not describe firmware flashing.

## 5. Bus-fabric path model

Reaper validates a read-only topology graph whose nodes may represent a root complex, bridge, switch, GPU endpoint, BAR/resource window, IOMMU domain, DMA path, host/device memory and display or peer-device path. Edges carry the protocol, direction, negotiated width/rate, ownership, bandwidth/error evidence, coherency requirements and provenance.

The policy distinguishes link degradation, queue/fence timeout, provider failure, resource exhaustion and telemetry absence. It can identify a suspected bottleneck or an inconsistent report, but it cannot retrain links, rewrite PCI configuration, remap lanes, reset a bridge or alter chip/firmware state. Those are DAK native-provider operations requiring explicit authority and hardware qualification.

## 6. Dropout and recovery decision

A recovery input binds the device generation, affected queues, outstanding submission identities, fence states, DMA mapping generation, last trusted pre-program snapshot and observed failure class.

Reaper may return one of these bounded decisions:

- `quiesce_and_isolate`;
- `revalidate_after_provider_reset`;
- `restore_verified_checkpoint`;
- `retry_idempotent_work`;
- `fallback_to_cpu`;
- `quarantine_device`;
- `require_operator_review`.

The policy never assumes that a timeout means a command did not execute. It rejects replay when side effects or completion state are unknown, rejects stale mappings/generations, requires bounded retry/time budgets and prefers quarantine when integrity cannot be established. DAK performs the operation and reports the resulting evidence; Reaper does not issue the reset.

## 7. Neural system strengthening

Reaper reuses the existing Neural Systems contract as a local deterministic model interface. A GPU optimization proposal may be scored against explicit target metrics such as throughput, p95/p99 frame time, transfer volume, memory pressure, error rate and power/thermal margin.

The proposal binds model ID/version, policy revision, target profile, evidence window, expected benefit, regression bounds, digest, provenance and expiry. It is advisory until DAK validates it, shadow-tests it, approves a reversible canary and confirms rollback availability.

The current `reaper.neural-network.v1` contract is deterministic and local-only. Its validator rejects remote-autonomous execution and implicit external export. Cloud-assisted proposals therefore require a separate versioned opt-in contract with explicit data classes, redaction, retention, export authorization, signing and result provenance. No current Reaper function gains network or GPU effects from this design.

## 8. Capacity and numeric rules

- Address and byte ranges use the target ABI's address/size width; stable IDs and cumulative counters use explicitly versioned widths. Checked operations reject overflow before plan acceptance.
- Registry size is not capped at four. Per-request work is bounded by explicit resource budgets and the actual provider-reported device limits.
- Do not confuse a larger metadata count with a larger device capability. Queue count, memory size, shader limits and link width must be evidence-backed.
- Never silently truncate counters, masks, descriptors or flags to a legacy field width.
- Preserve deterministic ordering and source/provenance links for identical inputs.

**Existing limitation:** the current C17 `reaper_hw_graph_plan` implementation still has fixed limits of 256 nodes and 32 queues per backend. This v1 specification does not claim those limits have been removed. A future planner revision must replace fixed internal arrays with caller-owned or safely allocated storage, target-sized counts, checked allocation and matching ABI/conformance updates before larger graphs can be advertised as supported.

## 9. Effects and test obligations

The pure reference-policy layer must not access files, network, clocks, GPU devices or host callbacks while validating a plan. DAK providers supply authenticated evidence separately. Conformance cases must cover:

- supported and unsupported formats, malformed sections, offset/alignment overflow and provenance mismatch;
- extensible talent registration, duplicate IDs, missing dependencies, cycles, effect denial and per-run budget exhaustion;
- missing/stale pre-program fields, device-generation changes and invalidated plans;
- topology path continuity, inconsistent link evidence, unknown counters and arithmetic overflow;
- uncertain completion, stale DMA generations, non-idempotent replay rejection, retry exhaustion and CPU fallback;
- local-only defaults, explicit cloud opt-in, rejected unredacted export, expired/unsigned proposals and rollback requirements;
- deterministic results across the tree-walk and VM reference engines.

## 10. Maturity statement

The existing Reaper hardware graph planner is a bounded advisory planner, the native MMIO API is a checked adapter contract, and Neural Systems v1 is a bounded local reference implementation. None of these alone submits GPU work or establishes privileged access.

This document defines the next shared contract. Implementation status may advance only when source, tests, CI evidence and target-hardware qualification prove the corresponding gate. DAK remains the owner of physical GPU effects; Reaper remains the owner of deterministic policy and language-level contracts.
