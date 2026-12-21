# Digital Necropolis — Backend Federation v1

**Status:** Contract foundation and Reaper policy module; provider wiring is not yet complete.  
**Owner:** Reaper backend policy.  
**Scope:** Ivan-VHS/Pytyliki, Reaper, OPlague, VentuSample, DAK and Kaskad.

## 1. Engineering interpretation

The fiction is translated into a durable, auditable archive system. An archive subject is a data artifact, machine snapshot, software execution trace, creative asset, operating-system image, or scientific record. The protocol does **not** claim to scan, preserve, reproduce, or transfer a human consciousness.

A "copy" is a short-lived, isolated worker created to index, verify, or derive from an archived artifact. It is not a human replica, impersonation model, or principal with inherited authority. No worker receives root access. All authority is explicit, least-privilege, time-bounded and quota-bounded.

## 2. Backend topology

| Layer | Owner | Responsibility |
|---|---|---|
| Control plane | Reaper | Canonical archive contract, lifecycle transitions, workflow orchestration, worker policy and provenance graph |
| Integrity plane | Pytyliki | Bounded native snapshots, deterministic records, checksums, evidence primitives and recovery validation |
| Evidence adapter | OPlague | Read-only device/package evidence, snapshot history, inspection provenance and evidence-case linkage |
| Creative artifact adapter | VentuSample | Immutable audio assets, creative-session descriptors, deterministic render inputs and licensing provenance |
| OS storage service | DAK | Capability-gated storage handles, signed content manifests, local service lifecycle and restore authorization |
| Research evidence adapter | Kaskad | Claim/proof/experiment records, computational evidence and revision-bound research provenance |

The six repositories remain separate products. Reaper owns policy; it does not absorb provider code or redefine their domain models. The canonical envelope lives in `schemas/digital-necropolis.archive.v1.schema.json`. Provider-specific metadata is validated by each repository's own schema.

## 3. Lifecycle and API contract

The logical backend operations are:

- `archive.stage`: validate a descriptor, authorization basis, source revision and provider locator.
- `archive.verify`: recompute the payload SHA-256, compare schema/version, and record a verification result.
- `archive.seal`: make a verified generation immutable at the logical API boundary; the storage provider enforces the actual write policy.
- `archive.index`: create searchable metadata without changing the archived payload.
- `archive.replicate`: create a bounded worker or storage replica with a declared purpose, capabilities, expiry and operation quota.
- `archive.restore`: restore into a new generation, verify it, and retain the source lineage. Never silently overwrite the last known-good generation.
- `archive.migrate`: move hot/warm/cold/offline tiers while preserving content hash and provenance.
- `archive.quarantine`: isolate integrity failures, malformed inputs, revoked authorization or incompatible schemas.
- `archive.expire`: apply the declared retention policy; legal hold blocks automated expiry.

Transitions are defined in `backend/digital_necropolis.v1.rpr`. The policy module performs validation and decisions only. It does not open files, call a network, calculate cryptographic digests, sign records, or touch hardware.

## 4. Translation of the source concepts

| Source concept | Backend implementation |
|---|---|
| Main capsule repository | Content-addressed immutable object store with versioned metadata, redundancy and recovery checks |
| Digital panel | Authenticated catalog/API for archive browsing, review and explicit restore requests |
| Consciousness derivatives | Isolated, task-specific worker replicas with restricted capabilities; no person replication |
| Vertical server stack | Logical storage pools and failure domains, not a required physical building layout |
| Citadel drones | Supervised maintenance workers for scrubbing, replication checks, index repair and capacity reporting |
| Self-cleaning connectors | Health-checked transport adapters with authenticated sessions, retry policy and integrity verification |
| Paper → cassette → implant | Hot/warm/cold/offline tier migration plus indexes and bounded caches |
| Self-healing floors/ceilings | Infrastructure telemetry and capacity/failure-domain policy; physical materials are outside software scope |
| Cryogenic preservation | Not implemented or implied; durability comes from verifiable media, redundant copies, scheduled scrubbing and tested restores |

A successful checksum is evidence of byte equality against a known digest, not proof of authenticity. Authenticity requires a trusted signature and key-management policy. CRC-32 is an error-detection aid only and must not be presented as a cryptographic integrity mechanism.

## 5. Security and durability invariants

1. Read-only is the default. Writes, deletes, restore, replication and network access each require a distinct capability.
2. There is no `root` capability in the archive-worker profile.
3. Every archived object has a stable ID, repository revision, source path or source identifier, parent links, schema version, content digest and verification result.
4. Replica permissions are a subset of the caller's grants. A replica cannot delegate, escalate, or extend its own expiry.
5. Worker TTL is at most 30 days in v1; every request has an explicit operation quota.
6. Archive writes are generation-based. Failed writes do not replace the last known-good object.
7. Restore creates a new generation and is verified before activation.
8. Quarantine is fail-closed. Unknown schema versions and digest mismatches are not silently accepted.
9. Retention, legal hold and deletion are explicit metadata. No "forever" or zero-power retention guarantee is made.
10. Secrets, credentials, private keys and raw session tokens are never archived as payload metadata.

## 6. Provider bindings

### Pytyliki

Use the existing `pl_snapshot_save_atomic` / `pl_snapshot_recover` path for bounded local snapshots, `pl_evidence_record_v1_validate` for observation envelopes and TRACE for ordered measurements. The current snapshot payload limit is 16 MiB. Large archive objects must be chunked or delegated to another provider; do not silently raise the core bound. The snapshot store's CRC-32 is not a substitute for SHA-256 or signatures.

### Reaper

Use the lineage graph and snapshot-audit primitives for parent relationships, deterministic shard comparison and generation review. `backend/digital_necropolis.v1.rpr` owns policy-only validation and allowed transitions. The reference runtime and partial native backend remain separate until conformance evidence exists.

### OPlague

Use existing device snapshots, delta/history and evidence-case infrastructure for hardware and driver-package records. Package inspection remains offline and bounded. Never extract, execute, install or load driver payloads as part of archival, indexing or replica creation.

### VentuSample

Use Creative Session, audio evidence and versioned pack manifests. Archive the seed, generator/preset revision, ordered processing operations, source hashes, licence IDs and render metrics next to the rendered asset. The archive path stays offline and does not become a DAW host or capture service.

### DAK

Implement storage orchestration as a user-space system service under Reaper policy. Reuse the kernel capability ledger for bounded access to storage objects and the signed content-manifest contract for published packages. Do not put archive indexing, network transfer, retention scheduling or general filesystem policy into the freestanding kernel.

### Kaskad

Archive claim records and computational evidence envelopes without rewriting source mathematics. The epistemic status of a claim is separate from the archive lifecycle state. A finite computation, checksum or sealed artifact is not a proof of a theorem. Kaskad remains documentation-first and does not become a general-purpose archive application.

## 7. Non-goals

- Human consciousness capture, mind uploading, biological cryopreservation or claims of defeating death.
- Autonomous physical robots, server-room access or hardware actuation.
- Unlimited network access, root identities, self-modifying workers or unbounded replication.
- Guaranteed millennial retention, zero-power storage or perfect signal delivery.
- Automatic ingestion of personal data, credentials, microphone recordings or private files.
- Replacing provider-specific stores, schemas, languages, ABI or scientific source material.

## 8. Acceptance gates

- JSON Schema validation rejects unknown fields, bad digests, invalid lifecycle states, expired workers and unsupported capability values.
- Reaper policy tests cover valid/invalid descriptors, every allowed and denied transition, capability escalation attempts and worker TTL/quota boundaries.
- Provider adapters preserve existing serialization and public APIs; migration is additive and versioned.
- Recovery tests verify last-known-good behavior and detect corrupted or truncated payloads.
- DAK authorization tests prove storage access is capability-gated and unavailable to the kernel by default.
- OPlague tests prove archival does not execute or extract package content.
- VentuSample tests prove archive metadata preserves deterministic render inputs, source hashes and licence IDs.
- Kaskad tests prove archive status cannot modify mathematical or epistemic status.

## 9. NEXT-10 implementation horizon

| Stage | Outcome / acceptance gate | Confidence | Status |
|---|---|---:|---|
| 1. Canonical envelope | Schema is versioned, strict and linked to provider metadata | High | In progress |
| 2. Reaper policy tests | Descriptor, replica and lifecycle decisions have positive/negative fixtures | Medium | Predicted |
| 3. Federation registration | Adapter IDs and ownership are added without mutating existing federation bindings | High | Predicted |
| 4. Pytyliki adapter | Bounded snapshot and evidence APIs expose a versioned archive provider contract | Medium | Predicted |
| 5. OPlague adapter | Device/package evidence maps to archive records without payload execution | Medium | Predicted |
| 6. VentuSample adapter | Creative-session and asset manifests map to immutable archive generations | Medium | Predicted |
| 7. DAK archive service | Reaper policy is enforced through kernel-issued storage capabilities | Low | Predicted |
| 8. Kaskad research adapter | Claims and experiments are archived without altering epistemic status | Medium | Predicted |
| 9. Recovery and migration | Cross-provider restore, scrub and tier-migration tests preserve hashes and lineage | Low | Predicted |
| 10. Federation conformance | All six adapters pass shared schema, security and lifecycle conformance | Low | Predicted |

### Known / inferred / unknown

- **Known:** the repositories already expose separate snapshots, evidence, lineage, capability, creative-session and computational-evidence mechanisms.
- **Inferred:** those mechanisms can serve as providers behind one Reaper-owned envelope without replacing their local domain models.
- **Unknown:** production key management, storage provider topology, deployment targets, retention schedules, restore SLOs and actual service-to-service transports. These must be decided before operational rollout.

## 10. Versioning

The envelope is `1.0.0`. Additive optional fields may be introduced under the repository's schema evolution policy. Breaking semantic changes require a new schema major version and a migration/compatibility record. Never reuse an archive ID for different bytes.
