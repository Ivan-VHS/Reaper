# Reaper Backend Federation v1

**Contract:** `reaper.backend-federation/v1`  
**Envelope:** `reaper.backend-envelope/v1`  
**Owner:** Reaper  
**Canonical executable registry:** `backend/federation.v1.rpr`  
**Machine-readable registry:** `.architecture/backend-federation.v1.json`  
**Status:** contract and registry validation; individual adapters retain their own implementation maturity.

## 1. Purpose

The federation joins the backend responsibilities of Reaper, Pytyliki, DAK/DuckOS, OPlague, VentuSample and Kaskad without merging their domains or turning each repository into a network service.

Reaper owns canonical typed domain contracts, effect and capability admission, backend selection, DABI64 dispatch policy, stable diagnostics and deterministic orchestration. Projects retain ownership of their own domain state and target-specific mechanisms.

The registry is not evidence that every listed capability is complete. Each binding has its own source and verification evidence. A missing adapter must fail as `unsupported_operation` or `unavailable`; it must not silently fall back to a more privileged route.

## 2. Repository responsibilities

| Repository | Backend responsibility | Reaper relationship |
|---|---|---|
| Reaper | Compiler/runtime backend, typed IR, effect and capability checks, intrinsic planning, dispatch, ABI and diagnostics | Canonical contract owner |
| Pytyliki | C11 native mechanisms, bounded memory, numeric/native kernels, target and device-facing primitives | Delegated native provider through explicit ABI contracts |
| DAK / DuckOS | Kernel and user-space services, IPC, supervisor, VFS, storage journal, service capabilities | OS service consumer; Reaper defines user-facing contracts, Pytyliki owns delegated low-level mechanisms |
| OPlague | Read-only device/package inspection, evidence, local transactions and reversible profiles | Local domain adapter and verified native Reaper FFI consumer |
| VentuSample | Offline DSP, graph/render contracts, preset storage and local processing | Audio-domain adapter; Pytyliki may provide verified native kernels |
| Kaskad | Mathematical records, exact computation support, finite verification and reproducible evidence reports | Optional research-support adapter; no change to mathematical semantics or proof status |

Kaskad remains documentation-first and mathematics-first. Its backend binding is optional support, not a new application or software-product backend.

## 3. Canonical request and response envelope

A backend call uses the same logical envelope whether the transport is in-process, DABI64, local IPC or a versioned file operation.

Request fields:

- `request_id`: correlation identity for one call.
- `contract_id` and `contract_version`: exact operation contract.
- `caller`, `operation` and `target`: explicit origin, requested action and execution route.
- `effects` and `capabilities`: declared effects and host-issued authority.
- `budget`: byte, step, queue and payload ceilings.
- `deadline_monotonic_ns`: deadline on a monotonic clock.
- `payload`: typed, bounded operation data.

Response fields:

- `request_id`, `status` and `result`.
- Stable `error_code` on failure.
- Optional `generation` for optimistic concurrency.
- `trace_id` for local diagnostic correlation.

Mutating operations additionally define `operation_id` and, where state can change concurrently, `expected_generation`. Pure operations do not receive artificial transaction or idempotency state.

Stable error vocabulary: `invalid_request`, `unsupported_version`, `capability_denied`, `resource_exhausted`, `deadline_exceeded`, `cancelled`, `conflict`, `unavailable`, `unsupported_operation` and `internal_error`.

## 4. Ownership and trust boundaries

1. Reaper validates types, effects, capability requirements, target compatibility and contract versions before dispatch.
2. The host or OS issues capabilities. A Reaper declaration, project manifest or adapter descriptor never mints authority.
3. Pytyliki implements only the native mechanism assigned to it and validates ABI layout, sizes, alignment, ownership and target support.
4. Domain repositories validate their own invariants again at the storage or device boundary.
5. No adapter may acquire filesystem, process, network, clock, shell, MMIO, DMA, IRQ or native-library access implicitly.
6. Network mode stays disabled. Any future remote transport requires a separate threat model, authentication contract, replay policy, quota design and explicit user/product approval.
7. Private source trees, secrets, tokens, local build outputs and unreleased compiler artifacts are not federation payloads.

## 5. Resource and concurrency rules

Every operation declares the limits relevant to its domain: maximum payload, memory reservation, operation steps, queue capacity, outstanding work, cancellation behavior and shutdown semantics.

Backpressure must be explicit. A full mailbox or exhausted resource budget returns a recoverable error instead of growing memory without limit. Handles, buffers, worker slots and transactions have one identifiable owner and a defined release path.

### Real-time audio isolation

VentuSample's audio-processing path is not the general control plane. The real-time path must not wait on disk, network, UI, a blocking lock, unbounded queue or compiler service. Parameter changes cross the boundary as bounded immutable snapshots or fixed-size messages. DSP work cannot inherit a general-purpose backend's allocation or scheduling permissions.

### OS and native execution

DAK keeps kernel, user-space service and storage responsibilities distinct. Privileged operations require OS-issued capabilities. Pytyliki mechanisms are called only through checked native contracts; Reaper does not treat a successful descriptor validation as proof that hardware access occurred.

## 6. Storage, determinism and recovery

There is no mandatory shared database. Each project owns its data and chooses a storage adapter appropriate to its product: filesystem, local transactional store, append journal, preset store or research corpus.

State-changing operations use a transaction or generation boundary when required. Recovery rules are domain-specific and must be tested against interruption and partial completion. Wall-clock timestamps are metadata; deadlines and elapsed-time calculations use monotonic time.

Pure Reaper operations must be deterministic for the same typed input and target profile. Where execution depends on an external event, the event must be explicit in a versioned trace if deterministic replay is promised.

## 7. Integration maturity

The existing repositories already contain different levels of backend implementation. This contract records the integration boundary; it does not upgrade every local profile to `implemented`.

- Reaper has the 13-foundation registry and a system-intrinsic backend with distinct implementation statuses.
- Pytyliki has a backend engineering profile, native modules and a Reaper ABI integration workflow.
- OPlague has local evidence transactions, a Reaper FFI route and read-only policy fixtures.
- VentuSample has offline audio/preset transactions and Reaper audio contract fixtures.
- DAK has executable Reaper IPC, supervisor and journal contracts.
- Kaskad has a separate scientific quality and evidence model; software integration must not rewrite the mathematics.

The binding manifests in each repository identify the current boundary and point to evidence. Use `specified`, `partial` and `implemented` only according to source and verification evidence. Documentation or a green schema check alone is never runtime evidence.

## 8. Versioning and change procedure

- Stable IDs use the `RPR-FED-NNN` namespace.
- The federation contract and envelope are versioned independently from DABI64.
- Additive optional fields may be introduced only when old consumers safely ignore them; incompatible changes require a new contract major version and an explicit migration.
- A contract change must update the central registry, schema, affected binding manifests, adapter fixtures, tests and dependency documentation in the same reviewed change set.
- Do not mutate `main` directly. Keep each repository's change reviewable and merge only after its own checks pass.

## 9. Non-goals

This contract does not require HTTP/REST, gRPC, a message broker, a cluster, cloud hosting, a global SQL database, remote device control, automatic driver installation, firmware writes, or an audio-device streaming host. These are separate product decisions, not implied backend features.
