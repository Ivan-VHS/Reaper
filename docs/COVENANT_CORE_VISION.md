# Covenant Core — Vision and System Boundaries

**Document:** covenant.core/vision/v1  
**Status:** Architectural vision; implementation is staged and evidence-gated  
**Initial delivery target:** Panopticon inventory model, Stage 1

## 1. Purpose

Covenant Core is the control plane for a family of repositories. It records what components exist, which interfaces they claim, how they depend on one another, who owns them, which version was inspected, and what evidence supports each status. It is not a universal source-code executor and it must not infer certainty from missing evidence.

The system is composed of five bounded subsystems:

1. **MCC — Межрепозиторный Контрактный Центр.** MCC is the authority for versioned, signed interface contracts, compatibility policy, consumer declarations, approvals and merge-time impact reports. It does not treat source discovery as contract approval.
2. **Storage core — durable system memory.** The storage engine owns entities, typed relationships, revisions, provenance, audit records and temporal history. It exposes an engine-neutral transaction and graph interface so the physical B-tree or LSM implementation can evolve independently.
3. **Aether Query (AQ) — native query language.** AQ is the strict, typed, deterministic pipeline language over the shared graph model. It owns parsing, type checking, planning and the common intermediate representation. SQL adapters are compatibility boundaries around AQ, not a second query authority.
4. **Covenant Studio — visual design and database development environment.** Studio is the shared-codebase web and desktop workbench. It visualizes entities and relationships, keeps source code visible beside the diagram, previews exact migrations and contract impacts, and requires explicit confirmation for destructive changes.
5. **Panopticon Daemon — collector, sorter and accountant.** Panopticon discovers local and remote repository units, records revision-pinned observations, classifies maturity and ownership, builds the dependency graph, marks missing/stale/duplicate observations, and reports health evidence. Its discovery mode is read-only.

A **shared event bus and canonical data model** connect all five subsystems; they are cross-cutting infrastructure, not a sixth subsystem. A versioned event envelope transports discovery results, contract proposals, approvals, migration proposals, health observations and audit facts. Each consumer authenticates the producer, validates the event schema and applies idempotent processing. The event bus is a delivery mechanism, not a source of truth: events become durable only after the storage layer acknowledges them. Every event carries a stable event ID, schema version, producer identity, aggregate ID, repository revision, creation time, correlation ID and payload hash. A consumer records its offset only after its transaction commits.

## 2. Shared entity and relationship model

Every discovered or authored object is represented by a versioned entity with the following logical fields:

| Field | Meaning |
|---|---|
| id | Stable opaque identifier derived from provider, owner, repository and a slash-normalized, case-preserving relative path or provider object ID |
| type | Extensible kind such as Core, Utility, UI, Driver, Service, Library, Script, Schema or Contract |
| owner | Accountable owner identity; unknown ownership is explicitly unknown |
| version | Declared component version, or an explicit unknown value |
| lifecycle | Alpha, Beta, Stable, Deprecated or Unknown |
| contract_ref | Exact MCC contract version, or empty when not yet governed |
| revision | Repository commit or immutable provider revision from which the observation came |
| state | Observed build, test, documentation and health state, each independently qualified |
| provenance | Source file, source revision, collector version, timestamp and observation method |
| attributes | Typed, bounded metadata; secrets and secret values are excluded |

Relationships are directed, typed and versioned. Examples include depends_on, implements, publishes, consumes, owns, generated_from and supersedes. The graph is allowed to contain cycles: real systems can be cyclic even when policy forbids them. Acyclicity applies only to explicitly constrained edge classes, such as immutable version ancestry or provenance lineage. A dependency cycle is therefore stored and reported as a policy violation; it is never erased to make the graph appear valid.

The initial Reaper implementation uses a compact positional representation to match the currently executable .rpr grammar. The logical field names and index mapping are documented in the Stage 1 implementation note. The positional encoding is an implementation boundary, not the final storage wire format.

## 3. Trust, contracts and lifecycle

MCC is the sole authority for accepted interface contracts. A contract is a signed, versioned object that defines operations, data structures, event envelopes, compatibility guarantees, response objectives, deprecation policy and consumer requirements. A service boundary verifies both the service identity and the contract signature/version. Cached, previously verified contracts permit degraded operation when MCC is unavailable; cache age and revocation freshness remain visible.

Discovery and contract authoring are deliberately separate. Panopticon can propose that a repository exposes an interface or consumes a field. It cannot make that interface valid by finding it. Code changes create a contract proposal; an owner or policy approves the next contract version. Contract changes generate migration and code proposals, never direct commits to another repository. A merge gate compares only the operations and fields each consumer declares it uses, then reports the exact affected consumers. An override requires the contract owner, an explicit reason and an immutable audit entry.

The initial stage does not yet implement MCC, signatures, runtime enforcement or CI merge gates. A first local snapshot ledger may use Reaper Capsule storage, but this is not the target graph database: it has no secondary query indexes, MVCC or graph transaction model. The inventory model reserves contract_ref and provenance slots so that later phases can add those functions without silently changing the meaning of existing records.

## 4. Storage and query boundaries

The target storage model is a labelled directed property graph with document-valued attributes. A storage interface separates the data model from the physical engine. The long-term engine must provide write-ahead logging, crash recovery, multi-version concurrency control, snapshot isolation, secondary indexes, transaction semantics and point-in-time history. Version and provenance ancestry are validated as DAGs; application dependency edges remain representable even when cyclic.

AQ is a strict, typed, deterministic pipeline language. PROBE selects data, BIND traverses or binds relationships and FILTER_PREDICATE restricts the stream. Ordering is promised only when an explicit key is present. Clock and random inputs are explicit values, not hidden global functions. The SQL adapters target compatibility, not a second semantic authority: aq-to-sql is read-only and legacy-oriented; sql-to-aq accepts a documented PostgreSQL-compatible subset and audits every permitted write.

No ORM may hide the generated query or migration. Studio displays the exact query plan and migration source before execution. Schema changes require explicit confirmation and a reversible plan where reversal is meaningful.

## 5. Security and audit model

The default is deny. Every connector receives only the scopes needed to read the selected repositories. Tokens are injected through the host secret store and are never serialized into entity metadata, audit events, console output or UI payloads. The collector stores required environment variable names, not values. Network requests use explicit destinations, bounded response sizes, timeouts and retries. Repository content is untrusted data and cannot alter collector policy.

Every meaningful operation emits a structured audit event with actor, action, resource, result, policy decision, source revision and correlation ID. The audit chain is append-only and queryable. Hash chaining provides tamper evidence, not a digital signature; cryptographic signer identity is a separate requirement. Retention and backup policies must be explicit.

Destructive operations are separate privileged workflows. The discovery daemon never writes to source repositories. Proposed changes are delivered as pull requests. Force-push is prohibited. Local destructive changes require an explicit approval step and a recorded rollback plan.

## 6. Deployment topology and failure behavior

The first production topology should be a single operator-controlled deployment with an embedded durable store, a local web surface and a read-only GitHub connector. The embedded form is a packaging choice, not a reason to collapse trust boundaries: the collector, query engine and UI still authenticate as separate logical principals. A server mode can be added later behind the same interfaces.

Discovery is eventually consistent. Each snapshot is revision-pinned and timestamped. A provider outage does not delete prior observations; it marks them stale and records the failure. Re-running a scan upserts by stable identity and revision instead of duplicating records. Health checks distinguish a valid response, malformed response, consecutive misses, and an operator-declared maintenance window. UNHEALTHY and GHOST must retain evidence and suppression metadata.

The service must fail closed when it cannot verify the source, contract or authorization. It may display cached information while explicitly labelling its age. It must not silently convert “not found” into “does not exist”.

## 7. Staged delivery and acceptance gates

| Stage | Deliverable | Exit evidence |
|---:|---|---|
| 1 | Panopticon inventory model, one provider, bounded language set, embedded store and simple web UI | clean install, repeatable discovery, revision pinning, indexed search, security tests and end-to-end UI tests |
| 2 | MCC extraction, compatibility analysis and CI merge gate | OpenAPI and database-schema fixtures, consumer impact reports, override audit |
| 3 | Native storage engine | transaction, MVCC, recovery, crash-injection and history tests |
| 4 | AQ parser, type checker, planner and common IR | grammar, deterministic replay, type and optimizer conformance |
| 5 | SQL adapters and PostgreSQL wire protocol | compatibility corpus and read/write policy tests |
| 6 | Covenant Studio | bidirectional diagram/code tests, migration preview and destructive confirmation |
| 7 | Runtime contract verification and health protocol | signature, cache, boundary and failure-mode tests |
| 8 | Expanded provider/language discovery and self-hosting | self-inventory, dependency DAG policy and clean-environment qualification |

A stage is complete only when its tests pass from a clean environment and the report states what remains unsupported. The current Reaper-only commit is a source-level inventory model and fixture, not a completed Stage 1 deployment. Its snapshot boundary is GitHub-only and its accepted source language is Reaper; other language labels are surfaced as unsupported observations. It does not claim to be the embedded database, GitHub scanner or web application. Those pieces require explicit host adapters that the current Reaper runtime does not expose.

## 8. Non-negotiable invariants

- **Self-hosting:** Covenant Core may inventory itself. No cycles are permitted among the Core implementation components; that restriction is checked as a policy over selected edge types, not as a storage-wide ban.
- **Zero trust:** every inter-service call and event has an authenticated producer, verified schema and explicit capability.
- **Observability first:** actions and failures are structured audit data; secrets never enter the audit stream.
- **No hidden behavior:** no implicit ORM, migration, repository mutation or elevated permission. The exact generated query and patch are reviewable before execution.
- **Evidence over confidence:** every claim is linked to revision-pinned evidence. Unknown, stale, unsupported and unverified are distinct states.
- **Read-only discovery:** observation never mutates the repository being inspected.
- **Idempotency:** repeated discovery updates the same logical entity and preserves revision history rather than creating duplicates.
- **Explicit graph policy:** cyclic dependencies remain stored and visible; only designated edge families carry an acyclicity constraint.
