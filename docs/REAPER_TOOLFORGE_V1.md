# Reaper Toolforge v1

**Contract:** `reaper.toolforge/v1`  
**Owner:** Reaper  
**Primary language:** Reaper (`.rpr`)  
**Native implementation anchor:** C17  
**Status:** policy, graph planning and contract validation implemented; privileged host execution remains delegated  
**Source of truth:** `applications/toolforge/`

## 1. Architectural decision

The deleted system-tool folder was a collection of unrelated entry points. Recreating its files one by one would preserve fragmentation and retain accidental implementation-language boundaries. Toolforge consolidates the useful responsibilities into one coherent control plane:

1. **Discover** — typed registries describe operations, packages, runtimes, platform profiles and repository relationships.
2. **Plan** — WorkGraph builds a bounded dependency DAG and calculates deterministic order, readiness layers, budgets and impact sets.
3. **Authorize** — Authority Broker derives the minimum capability scope and checks trusted, time-bounded approvals for sensitive operations.
4. **Stage** — TxnGuard prepares reversible state and records transaction identity before an adapter mutates anything.
5. **Verify** — Compat Radar, package checks, image-layout checks and Evidence Ledger validate the candidate result.
6. **Commit or compensate** — a trusted adapter commits atomically or runs a registered compensation. The journal records which outcome actually occurred.

```text
Reaper source / CLI
        |
        v
  Domain registries ---- Package resolver
        |                      |
        +----------+-----------+
                   v
              WorkGraph
       DAG / order / impact / budgets
                   |
                   v
            Authority Broker
      effects + least capability + approval
                   |
                   v
               TxnGuard
      prepare -> stage -> verify -> commit
                   |
           trusted System Host
          /         |          \
      filesystem  process    desktop/device
          |
          v
     Evidence Ledger
    provenance / replay / quality gates
```

Reaper owns plan meaning, policy, dependency order and validation. The existing System Host ABI owns the trusted OS dispatch boundary. The C17 implementation is a bounded algorithm/ABI seam, not a second product logic language.

## 2. WorkGraph contract

A plan uses the ten-slot node descriptor:

| Slot | Field | Rule |
|---:|---|---|
| 0 | id | Unique, stable node identifier |
| 1 | operation | Registered operation ID |
| 2 | target | Bounded resource/subject identity |
| 3 | depends_on | Unique dependency IDs; no self-edge |
| 4 | capabilities | Explicit host grants required by the node |
| 5 | effects | Declared semantic effects |
| 6 | budget_ms | 1..60,000 ms |
| 7 | memory_bytes | 0..1 GiB |
| 8 | flags | read_only, mutating, destructive, approval_required, idempotent, host_bound |
| 9 | compensation_id | Registered compensation key or `none` |

A plan is `[schema, id, version, nodes, max_budget_ms, max_memory_bytes, granted_capabilities, allowed_effects, compatibility, deterministic]`.

The validator checks operation registration, dependency existence, duplicate/self edges, cycles, operation/capability/effect consistency, policy flags and budgets. The conservative budget is the sum of all nodes, assuming serial execution. Memory is the maximum single-node reservation because the current executor contract is serial.

The native planner uses 128 nodes, up to 16 dependencies per node, a 3,600,000 ms plan ceiling and a 1 GiB memory ceiling. Individual node budgets are limited to 60,000 ms. The topological order uses the lowest stable node ID as its tie-break. Readiness layers are exposed as analysis data. A layer is not permission to execute effectful nodes concurrently: effect conflicts, shared resources, ownership and adapter scheduling still need explicit qualification.

`toolforge_plan_impact` computes the downstream invalidation closure for changed node IDs. It returns affected nodes in the same deterministic dependency order, making it possible to avoid rebuilding or rechecking unrelated work.

## 3. Authority is not an effect

An effect declares what an operation may do. A capability is authority supplied by a trusted host. A plan declaration does not issue a capability.

The broker:
- rejects unknown effects and capability names;
- requires every node's operation-specific capability;
- checks plan grants against each node's required scope;
- requires a trusted verifier result for privileged approvals;
- binds approval to one plan ID and digest;
- enforces an explicit validity window;
- rejects a receipt broader than the plan's declared capability set.

The trusted host must verify signer identity, the signature, the digest and any caller identity. Reaper validates the resulting envelope; it does not pretend that a boolean or a 64-character string proves cryptography.

## 4. Transaction state machine

`requested -> inspected -> planned -> authorized -> staged -> verified -> committed`

Failure paths use `failed -> rolling_back -> rolled_back`, or enter compensation from an authorized/staged/verified state. A transition requires the relevant evidence gate. Direct transitions such as planned → committed are rejected.

Destructive plan nodes require:
- mutating classification;
- explicit approval;
- a registered compensation ID.

The host adapter is responsible for durable journals, filesystem atomicity, locking, cleanup, crash recovery and the physical compensation. Toolforge owns the state contract and validates evidence before the host moves forward.

## 5. Package resolver

Package manifests carry:
- package ID and semantic version tuple;
- target and ABI;
- versioned dependencies;
- requested capabilities and effects;
- artifact digest, provenance and signature state.

The resolver rejects duplicate IDs, missing dependencies, major-version mismatches, insufficient minimum versions and dependency cycles. Admission additionally requires a matching target and a trusted verifier result. It does not download, write or run an artifact.

## 6. Compatibility and image composition

Compat Radar validates host-supplied PE metadata and runtime profiles. It distinguishes a compatible launch plan from a blocked mismatch and a review-required trust state. It does not read arbitrary executable bytes, inject DLLs or launch a process.

Image Composer validates a declared layout before a host writer runs:
- image size and partition count limits;
- unique partition labels;
- aligned starts and sizes;
- no overlap or out-of-image extents;
- presence of the declared boot partition.

A valid layout is not a written image, and a manifest's signature state is not cryptographic proof without the trusted verifier.

## 7. Workspace Studio

Workspace tiling uses a deterministic grid and minimum window sizes. The same input order yields the same coordinates. Theme and window descriptors are checked before presentation. Command routing accepts a fixed command vocabulary and a list of argv elements; shell-string parsing is absent.

The existing native desktop host remains the owner of compositor, window, input and surface operations.

## 8. Evidence Ledger

Every event binds:
- monotonic sequence;
- subject and event kind;
- source, payload and event digests;
- predecessor digest;
- producer identity and trusted verification status.

Reaper checks envelope shape, sequence continuity and predecessor links. The trusted host verifies the actual hash computation and signer chain. A pending or unverified event cannot be admitted as a verified quality gate.

## 9. Migration from the deleted tool surface

`registry.rpr` maps all 66 former source entries into 12 domain areas and points each to a registered Reaper API or an explicitly named C17 host-bridge symbol. The mapping validator rejects API names outside the replacement API catalog. This preserves provenance and prevents silent loss. It is not a one-file-for-one-file port: the old entry points are replaced by shared contracts and unified orchestration.

The source map deliberately marks host-only responsibilities—hardware enumeration, desktop presentation, PE byte acquisition, image writing and process launch—as adapter-owned. No placeholder is reported as an implementation.

## 10. Verification gates

| Gate | Evidence |
|---|---|
| Registry | 12 unique domain records, 66 unique migration paths and every replacement API checked against an allowlist |
| Graph | Positive plan, stable order, cycles, missing dependencies, denied capabilities and budget boundaries |
| Impact | Downstream closure includes dependents and excludes unrelated nodes |
| Authority | Trusted receipt, expired receipt, missing scope and over-broad scope |
| Transaction | Legal path, illegal shortcut, failed verification and compensation |
| Packages | Version-compatible dependency order, missing dependency, target mismatch and untrusted signature |
| Compatibility | PE architecture/magic consistency, runtime negotiation and host-resource limits |
| Image | Alignment, overlap, bounds and boot partition |
| Workspace | Deterministic tiling, minimum geometry, palette and shell-free argv |
| Native | C17 graph validation, deterministic order, dependency errors, cycles, unknown/denied capability and effect masks, resource ceilings and compensation checks |

## 11. Maturity boundary

Implemented in Reaper: registries, plan validation/order/layers/impact, package resolution, compatibility decisions, image geometry, workspace models, transaction gates and evidence-envelope checks.

Implemented in C17: bounded, allocation-free plan validation/order and a table-driven System Host operation bridge.

Still requires a qualified target adapter: physical hardware discovery, PE byte reads, game process launch, actual image writes, package downloads, cryptographic signature verification, durable transaction journal, compositor presentation and external release publication. These must acquire target-specific evidence before their state can be promoted.
