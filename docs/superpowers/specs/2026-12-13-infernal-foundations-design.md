# Infernal Foundations v1 — Design

Date: 2026-12-13  
Repositories: Ivan-VHS/Reaper and Ivan-VHS/DAK  
Status: implementation slice; hardware- and provider-dependent stages remain gated

## Intent

Give the ecosystem four reliable foundations: offline-first local data decisions (Phantom Mesh), content-addressed integrity and attestation boundaries (Crypto Fabric), actionable engineering-debt gates (Splinter), and telemetry-aware energy scheduling advice (Power Governor).

The implementation is deliberately split by ownership. Reaper owns portable policy, language contracts and compiler-side artifact handling. DAK owns OS integration, native bounded services, and any future hardware enforcement. The existing RMSP protocol, event journal, trusted Vault delivery path and host telemetry are reused rather than duplicated.

## Goals

- Provide deterministic, testable policy contracts for all four foundations.
- Implement bounded native DAK primitives for CRDT merge, content identity, debt admission/resolution and advisory power decisions.
- Connect Reaper's CAS/attestation facade to its existing SHA-256 implementation and require a real signature-verifier callback.
- Keep offline data availability honest: no invented responses when both local and remote sources are unavailable.
- Make every action bounded, typed and auditable; preserve existing ABI and repository ownership.

## Non-goals and anti-goals

- No second network protocol, fake DNS/HTTP stack, fake object store or placeholder vector database.
- No claim that prefetch uses ML, that QUIC transport or durable mesh replication is implemented, or that CRDT coverage is universal.
- No ZK proofs, Ed25519 implementation, general-purpose secure key store, or encrypted filesystem in this increment.
- No production fault injection, automatic service killing, or organization-wide blocking based on an unreviewed debt item.
- No PMIC register writes, near-threshold voltage, adaptive body-bias, clock gating, CPU pinning or claims of a fixed efficiency gain.
- No kernel integration of hosted cryptography, network protocol parsing or policy runtimes.

## Approaches considered

1. One shared monolithic service in each repository. Rejected: it duplicates ownership, mixes policy with privileged I/O and creates unsafe hardware/network assumptions.
2. Documentation-only architecture. Rejected: it would not provide executable invariants or regression coverage.
3. Split policy/native slices with explicit providers (selected). Reaper supplies deterministic policy and the Repo Fabric API; DAK supplies host-testable C11 primitives and tests. Providers for networking, signatures, persistence and hardware remain explicit capabilities. This matches the current repository boundaries and makes unsupported operations fail visibly.

## Design

### Phantom Mesh
Use existing RMSP v1 for peer/session transport and existing journals for durable operation ordering. Add bounded LWW-register and PN-counter merge primitives in DAK. Reaper's policy chooses among verified fresh local data, explicitly permitted stale data, remote data, a declared local analogue, or unavailable. No silent synthetic success.

### Crypto Fabric
Use domain-separated SHA-256 content IDs for the first interoperable CAS slice. Reaper's C17 facade calls the existing SHA-256 implementation and exposes signature verification only through a trusted provider callback. DAK gets an independently authored SHA-256 content-ID primitive and an attestation interface that checks content identity, key trust and provider verification in that order. Signature algorithms and trust-store provisioning remain provider-owned.

### Splinter
DAK provides a fixed-capacity caller-owned debt ledger, module/dependency gates and evidence-gated resolution. Reaper provides deterministic policy decisions. Fault injection remains an explicit test-only sandbox activity and is not part of the production daemon.

### Power Governor
DAK consumes normalized telemetry supplied by an authorized host adapter and returns advisory states. Reaper exposes the same policy in the language layer. Unknown sensor data remains unknown. The module never writes hardware registers or changes system-wide clocks, voltages or task priorities.

## Constraints and acceptance

- C17 in Reaper; C11 in DAK. No new third-party dependencies.
- Every merge, validation, gate and policy is tested with positive, negative and boundary cases.
- C interfaces are heap-free and bounded; no freestanding kernel target is linked to hosted providers.
- A verifier/key-store or hardware provider that is absent returns a typed unavailable/denied result.
- CI and PR checks, not a documentation assertion, decide whether this increment passes.

## Remaining implementation calls

- SHA-256 is the v1 CAS digest; BLAKE3/SHA3 can be added only with versioned algorithm negotiation and cross-platform test vectors.
- Stale-data eligibility remains an application/domain policy input; safety-sensitive state is never downgraded by remote or cached values.
- Fault-injection experiments require an isolated test environment and explicit opt-in.
- Hardware control requires a separately reviewed platform driver/PMIC adapter and device-specific qualification.
