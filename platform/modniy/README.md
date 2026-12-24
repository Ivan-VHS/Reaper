# Modniy — cross-repository local service fabric

**Modniy** connects independently owned Ivan-VHS products through one bounded local service protocol. It is an integration layer, not a monolithic application and not a replacement for the systems that already own identity, installation, security, UI or domain behavior.

**Bootstrap status:** the first contract-validation slice is implemented in Reaper. The local IPC router, service supervisor and peer adapters are specified as later work; they are not claimed to be running.

## What Modniy unifies

- **Commands and plans:** one typed request/response envelope for asking a product-owned service to prepare or perform a declared operation.
- **Events and progress:** correlated progress, completion, cancellation and status messages with bounded payloads and queues.
- **Service discovery:** versioned manifests that state what a service provides, what it needs, which local transports it supports and which host effects it may request.
- **Health and diagnostics:** common readiness/liveness states and structured failure identifiers without inventing product-specific success.
- **Workspace and notifications:** common delivery contracts while each product retains its own records, persistence and domain rules.
- **Compatibility:** explicit protocol versions, dependency checks, source provenance and conformance evidence.

## Architecture

```text
                MORA / product workbenches
             (presentation remains product-owned)
                           |
                    Modniy client API
                           |
              local message / event envelope
                           |
                Modniy local service host
               /          |             \
       service registry  bounded queues  policy gate
               |          |             |
     +---------+----------+-------------+------------------+
     |         |          |             |                  |
    DAK      Pytyliki   MEMENTO       OPlague           VentuSample
   host       native     state        evidence          offline audio
     |         |          |             |                  |
  DuckID      BAV       Ynifed         Kaskad             SAM
  Installer   security  context       research           merge policy
                                  Kungen content
```

The diagram shows intended adapter relationships, not a claim that these services are already connected. The first implementation is host-side and local-only. DAK's kernel is not required for the bootstrap and is not assumed to provide a completed user-space service runtime.

## Ownership map

| Existing owner | Modniy exposes | What remains with the owner |
|---|---|---|
| **DAK** | Host lifecycle, capability admission, local service supervision | OS, kernel, device, process, storage and privilege enforcement |
| **Reaper** | Shared typed message contracts, plan validation and compatibility policy | Reaper language semantics, compiler/runtime and application policy |
| **Pytyliki** | Bounded native host mechanisms, resource measurements and native adapters | C11 mechanisms, ABI and target-specific implementation |
| **DuckID** (inside DAK) | Session identity reference, never raw credentials | Authentication, OIDC, signing keys, session lifecycle |
| **BAV** | Security findings and artifact-trust evidence | Scanning engines, policy verdicts and security evidence |
| **IVHS-Installer** (inside Reaper) | Release catalog and installation-plan interface | Package discovery, digest verification, safe extraction and install transaction |
| **MEMENTO** | Typed workspace/task state and recovery operations | RIFT schemas, local persistence, history, undo and recovery |
| **Ynifed** | Read-only repository graph and decision-context queries | YNI graph semantics, decision archive and provenance |
| **SAM** | Merge eligibility and queue-status query | PR policy, human approval, GitHub auto-merge requests and merge receipts |
| **OPlague** | Read-only device and driver evidence | Device inventory, package inspection and separately approved Windows lifecycle actions |
| **VentuSample** | Offline audio job planning and status | Audio generation, DSP, rendering, project formats and device I/O |
| **Kaskad** | Research-record and evidence lookup | Mathematical definitions, proofs, claims and epistemic status |
| **Kungen** | Learning-content/catalog lookup | Curriculum, methodology, training and editorial authority |

One domain artifact has one canonical owner. Modniy routes requests; it does not copy source engines, maintain duplicate databases or rewrite specialist behavior.

## Protocol v1

All v1 transports are local IPC: Unix-domain sockets, Windows named pipes, and stdio for isolated tests. TCP, cloud relay and arbitrary remote peers are out of scope.

The envelope in `schemas/modniy.message.v1.schema.json` defines:

- `request`, `response`, `event`, `progress` and `cancel` message kinds;
- stable message, source, target, contract and correlation identifiers;
- explicit millisecond timestamps supplied by the host;
- optional absolute deadlines and bounded JSON payloads;
- fail-closed rejection of unknown fields, contracts and message kinds.

Default limits are 1 MiB per message, 256 queued messages and 32 in-flight requests per service. These are conservative protocol ceilings for the first profile, not measured throughput claims. Implementations may choose lower limits; they may not silently exceed the negotiated limits.

Delivery is local and bounded. The sender must tolerate service restarts and rejected/full queues. A successful enqueue is not a durable-delivery guarantee. Durable records remain with MEMENTO or the owning product. Ordering is guaranteed only within a single connection, not globally across all services.

## Security model

1. Local IPC only; no remote listener in v1.
2. Every service is disabled by default and must be explicitly enabled by the host.
3. A manifest declares requested effects; it never grants them.
4. DAK or the active host independently grants narrow capabilities for a specific operation and scope.
5. Unknown services, contracts, message fields, transports and effects are rejected.
6. Modniy does not load arbitrary shared libraries, execute imported source, invoke shell text or install packages itself.
7. Device writes, driver changes, firmware, repository writes, package installation and process creation stay behind the owning host/product approval path.
8. BAV findings are evidence, not a blanket trust guarantee; checksums, signatures and provenance remain distinct.
9. DuckID credentials and signing material never appear in event payloads or logs.
10. No hidden telemetry, network forwarding or background synchronization.

## First peer integrations

The adapter sequence is deliberately staged:

1. **Reaper + Modniy core:** validate the registry, service descriptors and message envelopes. This is the bootstrap slice in this branch.
2. **DAK host adapter:** expose service lifecycle and capability-admission decisions through a reviewed local IPC boundary. This is not kernel functionality.
3. **MEMENTO adapter:** expose explicitly scoped workspace/task state and recovery calls without moving RIFT persistence into Modniy.
4. **DuckID + BAV adapters:** provide session references and security evidence with no credential or scanner duplication.
5. **Pytyliki, OPlague and VentuSample adapters:** native/host inspection, read-only device evidence and offline audio operations. Real-time audio callbacks are never routed through Modniy.
6. **Ynifed, SAM, IVHS-Installer, Kaskad and Kungen adapters:** read-oriented context, merge readiness, release/install plans, research records and learning catalogs.

Each adapter advances independently through `planned → specified_only → implemented → verified`. `verified` requires an immutable source revision, artifact provenance, positive/negative/boundary conformance tests and a reproducible host check. A manifest or passing schema check alone is not runtime integration evidence.

## Bootstrap commands

From the Reaper repository root:

```sh
python -m reaper.modniy validate
python -m unittest tests.test_modniy -v
```

The validator is read-only. It checks the module registry and the bounded message contract. It does not start processes, open sockets, grant capabilities, contact GitHub or claim that peer adapters are available.

## Not in v1

No distributed service mesh, shared SQL database, global identity store, replacement UI framework, replacement package manager, universal plugin loader, automatic code synchronization, cross-repository writes, automatic PR merging, kernel service manager, or real-time audio transport.

The goal is to make products compose safely through small, explicit interfaces—not to turn all repositories into one oversized runtime.
