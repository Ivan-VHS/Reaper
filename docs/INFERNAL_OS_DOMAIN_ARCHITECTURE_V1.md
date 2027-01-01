# Infernal OS domain architecture v1

**Project:** Reaper  
**Platform relationship:** DuckOS  
**Status:** architecture contract; no executable Infernal OS service implementation is claimed  
**Source proposal:** user-supplied `INFERNAL OS / DuckOS Core` vertical slice

## 1. Decision

Infernal OS is modeled as a **domain system and reference simulation hosted by Reaper**, with privileged operating-system behavior delegated to DuckOS providers. It is not a second kernel inside Reaper, and it is not a new set of implicit syscalls.

The submitted vertical slice is useful as a domain vocabulary and workflow sketch. It is not valid current Reaper source: its Rust-like `struct`, `enum`, `impl`, `Vec`, reference, `Result` and macro forms exceed the source and compiler surface currently qualified by this repository. Keep it as a proposal until its types, effects, ownership, lowering and conformance behavior have real implementations.

The architecture is split into five ownership zones:

1. **Reaper language and domain policy** — records, state transitions, validation, use cases, deterministic projections and diagnostics.
2. **Reaper application orchestration** — use-case coordination, transaction boundaries, idempotency and audit intent.
3. **DuckOS system provider** — process, storage, device, service, network and privileged operations. DuckOS remains authoritative for granting capabilities.
4. **Pytyliki / trusted platform adapters** — bounded native mechanisms that require target-specific execution; adapters must expose versioned contracts.
5. **Presentation client** — a read-only dashboard projection using MORA presentation tokens; it cannot create authority or call kernel mechanisms directly.

## 2. Target module layout

The following is the proposed ownership map. These directories are not yet executable Reaper modules; create source files only after the required language/IR capabilities pass their gates.

```text
domains/
  infernal_os/
    model/
      capsule
      materials
      subject
      infrastructure
      derivative
    policy/
      water_analysis
      material_qualification
      capsule_integrity
      lifecycle
      resource_limits
    application/
      analyze_water
      qualify_materials
      prepare_capsule
      seal_subject
      inspect_infrastructure
      schedule_derivative
    ports/
      capsule_repository
      water_sample_source
      infrastructure_provider
      capability_authority
      audit_sink
      monotonic_clock
    providers/
      reference/
      duckos/
    read_models/
      dashboard_snapshot
applications/
  infernal-console/
tests/
  infernal_os/
```

Dependency direction is strict:

```text
presentation -> application read API -> read models
application -> domain model + policy + ports
providers -> ports
policy -> domain model
domain model -> no runtime / UI / OS dependency
```

The domain does not import a DuckOS kernel header, UI widget, C runtime, filesystem implementation or process handle. Providers implement ports; they do not redefine domain rules.

## 3. Domain model and invariants

The proposal's terminology can be retained, but its data must be treated as bounded simulation/domain records. Names such as `TrueIce` or `ConsciousnessStream` do not establish physical, biological or consciousness-transfer behavior.

| Proposal concept | Domain ownership | Required contract |
|---|---|---|
| `PPUMatrix` | Capsule materials | Finite, positive measurements; units and deployment-approved min/max bounds; versioned material profile |
| `TrueIce` | Material qualification | Purity is measured or supplied by a verified analyzer, finite and within the declared range; never hard-coded to 1.0 |
| `WaterState` | Water-analysis result | Decision includes algorithm version, sample count, units, metrics, reason code and provenance |
| `ConsciousnessStream` | Subject/session read model | Identity and operational status are provider-backed metadata; UI cannot assign privilege or fabricate connectivity |
| `InfrastructureRegistry` | Infrastructure inventory | Stable IDs, capacity, provider identity, health, freshness and observed evidence |
| `Derivative` | Scheduled work item | Explicit task identity, owner, resource budget, lifecycle and cancellation state; no claim that a copy of a person is created |

### Water-analysis semantics

The submitted function sums raw measurements and compares the total to fixed thresholds. That result changes when the number of samples changes, even if the underlying per-sample measurements are identical. The proposal also does not reject NaN or infinity.

Do not silently change this algorithm while preserving its name. Before implementation, a versioned analysis profile must define:

- measurement units and accepted range;
- required or bounded sample cardinality;
- aggregation rule (the submitted draft is `sum-v1`);
- thresholds and their calibration source;
- handling of missing, stale, non-finite and corrupted measurements;
- deterministic reason codes and provenance.

A future normalized/mean-based method must be a separately versioned algorithm with its own fixtures. Every numeric input must be checked for finiteness and range before aggregation.

### Material and capsule integrity

The current integrity predicate allows low purity whenever `rust_layer_active` is true. This couples an unrelated shielding flag to a material-quality bypass. The replacement policy must independently verify material dimensions, density, corrosion/shield state, material qualification, sample approval and subject/capsule compatibility. No single boolean may waive another invariant.

The `rust_layer_active` field may remain descriptive material metadata; it must not function as a security override.

## 4. Capsule aggregate and lifecycle

A capsule is one aggregate with a stable ID, subject reference, material profile, water-analysis reference, state, generation and audit references. State changes go through one application use case and one repository contract; callers cannot mutate individual flags independently.

Canonical lifecycle:

```text
DRAFT
  -> MATERIALS_VALIDATED
  -> SAMPLE_APPROVED
  -> READY_TO_SEAL
  -> SEALING
  -> SEALED

Any pre-seal state -> REJECTED or CANCELLED
SEALING -> FAILED
```

Terminal states are immutable. A correction creates a new aggregate generation or a new preparation attempt; it does not rewrite a sealed history.

The seal use case must:

1. validate all inputs and the current aggregate generation;
2. verify provider-issued capabilities for the requested action;
3. reject unsupported targets and unavailable providers before side effects;
4. acquire or confirm an idempotency key;
5. transition to `SEALING` using an expected-generation check;
6. persist the committed state and audit evidence at one declared commit boundary;
7. return a typed success or failure, retaining the prior committed state on rejection.

Retries are allowed only for operations defined as idempotent. A stale generation returns a recognizable conflict. If the underlying provider cannot offer an atomic commit, the contract must define a bounded prepare/commit/compensate sequence and its recovery evidence; do not pretend that an in-memory flag change is durable sealing.

## 5. Capability and security model

Remove authority from caller-controlled booleans. In particular:

- `root_access` is not a domain field that a dashboard can initialize to `true`;
- `internet_uplink` is provider-observed connection status, not permission;
- `skip_verify` is not an accepted production option;
- `force_purge` is a separate maintenance operation with explicit authorization, confirmation, audit and recovery policy;
- `allow_fallback` is a deployment/provider policy, not an unconditional default.

Capabilities are granted by DuckOS or a trusted host authority and checked at the provider boundary. Suggested application capabilities are `water.sample.read`, `capsule.prepare`, `capsule.seal`, `subject.snapshot.read`, `infrastructure.inventory.read`, `infrastructure.probe` and `derivative.schedule`. A manifest can request a capability; it cannot grant one.

The boundary uses bounded opaque handles and structured values. No raw kernel pointer crosses a privilege boundary. DABI64 remains the user-entry, call-frame and value-layout contract; it is not a syscall dispatcher and is not interchangeable with `ivan-vhs.duckos-system-services.v1`.

## 6. Infrastructure and middleware

The `flow_weave` responsibilities belong in an infrastructure application service backed by a provider port.

- `summon_drone` becomes a request to provision or register an agent through an authorized provider; it must return an identity and lifecycle result, not just append an enum.
- A probe returns timestamped evidence and a typed health result. A non-zero bat-colony count is not proof that a floor has no cracks.
- Light calibration consumes an explicit sensor/profile input and returns a validated setting. Internet connectivity alone must not decide a physical aperture angle.
- All inventories, queues, work items, retries and retained telemetry are bounded by configuration.
- Long-running work has deadlines, cancellation, resource quotas, backpressure and deterministic shutdown behavior.
- A missing native provider returns `unsupported` or `provider_unavailable`; it must never be replaced with a successful placeholder result.

The reference provider is deterministic and clearly marked as simulation-only. It is useful for state-machine and policy tests, not evidence of hardware access.

## 7. Dashboard and presentation boundary

The dashboard receives a versioned read model such as `DashboardSnapshot`. It does not construct the subject, assign access, open network connections, seal capsules, purge data or spawn work directly. User actions become typed commands handled by application use cases.

Presentation is separate from domain policy. Use the existing **MORA Light / MORA Dark** design system rather than creating an independent `Infernal Dark` design system. Preserve accessible contrast, explicit unavailable/denied/stale states and a clear distinction between provider-observed facts and simulated values.

The submitted brightness function also needs an explicit range check and a correctly named angle/percentage field; rendering must not silently display values outside the physical profile's configured range.

## 8. Error, transaction and observability contract

Public use cases return typed results. At minimum, distinguish:

- invalid argument / unsupported enum;
- non-finite or out-of-range measurement;
- policy rejection / integrity failure;
- capability denied;
- stale generation / idempotency conflict;
- resource exhausted / queue full;
- deadline exceeded / cancelled;
- provider unavailable / unsupported target;
- persistence failure;
- internal invariant failure.

Every operation carries a correlation ID and emits a bounded structured audit record with actor/process identity, subject/capsule ID, operation, generation, decision, reason code and timestamp. Use monotonic time for deadlines and wall-clock time only for human-readable audit timestamps. Logs must not contain secrets or unbounded source payloads.

## 9. Backend and compiler evolution gates

This architecture must not overstate today's backend:

- The Python reference runtime is the compatibility baseline for current broad semantics; it is not a substitute for native target support.
- The native C17 track is experimental and emits host C17 source for a narrow scalar Typed IR subset. It is not a freestanding DuckOS kernel compiler.
- The current Typed IR C17 emitter is limited to one parameter-free function and one basic block for its qualified scalar slice. It does not provide aggregate layout, full CFG/SSA, system-call lowering, object emission, linking, loading or a final DuckOS ABI.
- DuckOS system-service operations 111–130 remain versioned contracts; their manifest does not register executable handlers.
- The current source proposal must not be added as a runnable `.rpr` file.

Implementation order:

1. **Domain contract:** settle measurement units, thresholds, limits, aggregate lifecycle, errors and audit fields; add positive, negative and boundary fixtures.
2. **Language representation:** add only the required records, enums/tagged unions, fixed-width values, bounded collections, typed results, ownership and effects through a versioned Reaper language/IR change.
3. **Application layer:** implement use cases against ports; prove idempotency, optimistic concurrency, rollback and deterministic replay in the reference baseline.
4. **Provider layer:** implement a separate DuckOS provider and capability broker integration; qualify its versioned ABI independently of DABI64.
5. **Presentation:** expose read-only dashboard projections and command endpoints; test that UI state cannot grant authority or bypass policy.
6. **Native target:** qualify each backend stage separately—typed IR, service-call lowering, target ABI, object/linker, boot entry and emulator tests. Do not advertise freestanding support before all target gates pass.

## 10. Acceptance criteria

The architecture can advance from design-only only when all of the following are true:

- schemas and versioned contract fixtures validate deterministically;
- every lifecycle transition has accepted and rejected tests;
- NaN, infinity, empty input, oversized input, threshold boundaries and invalid units fail with stable diagnostics;
- the water algorithm's cardinality and calibration are fixed by a versioned profile;
- material checks cannot be bypassed by descriptive flags;
- duplicate requests and stale generations cannot seal twice or overwrite newer state;
- capability denial causes no side effect;
- provider failure, timeout, cancellation and queue saturation preserve a documented safe state;
- the reference provider is labeled simulation-only;
- the dashboard cannot mint capabilities or call privileged mechanisms;
- the actual parser, type checker, IR verifier, backend and target tests—not just manifest validation—support every feature claimed as executable.

## 11. Non-goals

This contract does not implement a kernel, hardware drivers, real cryogenic/material science, consciousness transfer, autonomous agents, a distributed service cluster, a hosted backend or a physical capsule. Those claims require independent product, scientific, hardware and safety evidence. The scope here is a testable Reaper domain architecture with an explicit DuckOS integration boundary.
