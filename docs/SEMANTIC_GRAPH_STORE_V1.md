# Semantic Graph Store v1

**Status:** implemented host-side persistence slice with a Reaper-native admission contract.  
**Owner:** Reaper semantic core.  
**Sources:** `reaper/semantic_graph.py`, `reaper/semantic_impact.py`, `reaper/semantic_store.py`, `selfhost/semantic_store_contract.rpr`.  
**Schema:** `reaper.semantic-snapshot/v1`; SQLite schema version 1.

## 1. Purpose and placement

SemanticGraph is the deterministic, typed dependency projection. SemanticGraphStore adds the missing durable boundary: immutable snapshots, ordered revision history, optimistic concurrency and integrity verification.

The store is deliberately downstream of the canonical Reaper representations:

```text
.rpr source
  -> current Reaper frontend / semantic checks
  -> canonical Typed IR and MIR/CFG
  -> validated SemanticGraph projection
  -> SemanticGraphStore transaction
       -> immutable snapshot
       -> source head + revision history
       -> downstream invalidation report
```

The graph remains an inspectable dependency projection. It is not a replacement for control flow, MIR, CFG, effect sequencing or canonical source semantics.

## 2. Durable snapshot contract

A snapshot records:

- stable source identity and caller-computed source SHA-256;
- monotonically increasing per-source revision;
- canonical graph projection and graph SHA-256;
- parent snapshot identity;
- deterministic downstream invalidation report;
- content-addressed snapshot identity and host creation timestamp.

Snapshot identity is SHA-256 over canonical JSON containing the versioned schema, source identity, revision, source and graph digests, parent identity, graph projection and invalidation report. The timestamp is intentionally outside that identity payload.

The graph projection is serialized with sorted keys, compact separators and finite JSON values. The strict SemanticGraph decoder rejects unknown schemas, additional/missing fields, malformed records, forged node identities, invalid ports, type mismatches and cycles before a stored graph is admitted.

## 3. Atomic revision protocol

The host adapter uses SQLite with WAL journal mode, foreign-key checks and FULL synchronous durability.

A writer supplies the revision it previously read:

- `expected_revision = 0` creates the first snapshot;
- a matching current revision may append the next immutable snapshot;
- a stale revision raises `SemanticRevisionConflict` and leaves the head unchanged;
- identical source and graph digests with no explicit invalidation request are an idempotent no-op;
- source history is append-only; the head pointer advances in the same SQLite transaction as the snapshot insertion.

Each write uses `BEGIN IMMEDIATE`. Revision comparison, parent selection, snapshot insertion and head advancement happen while the write transaction is held. A failed validation or database mutation rolls the transaction back.

This is optimistic concurrency control for one local SQLite database. It is not a distributed consensus protocol or multi-host collaboration service.

## 4. Invalidation and provenance

For a changed graph, the store identifies changed node identities, additions/removals and changed dependency targets. It invokes the existing `plan_invalidation` implementation against both the previous graph and the next graph, then reports affected nodes that still exist in the new graph in deterministic topological order.

The report includes changed nodes, invalidated nodes, minimum known dependency depth, base/current graph digests and the explicit marker `execution = analysis_only`.

A label-only rename does not change semantic node identity and therefore invalidates no downstream values. It may still create a new snapshot because the human-facing graph projection changed. A semantic change invalidates the transitive consumers identified by the graph; the store does not recompute them.

## 5. API

The Python host adapter exposes:

| API | Contract |
|---|---|
| `SemanticGraphStore.commit(..., expected_revision=...)` | Validate and atomically append a snapshot or return an idempotent no-op |
| `lower_and_persist_processor_fabric(...)` | Run the existing verified Pytyliki PPF-to-Reaper graph lowering, then persist the result through the same revision protocol |
| `load(source_id)` | Load and integrity-check the current source head |
| `history(source_id, limit=...)` | Read bounded newest-first immutable history |
| `load_snapshot(snapshot_id)` | Restore a specific historical snapshot |
| `verify()` | Check SQLite integrity, snapshot digests, revision chains and current heads |

The store enforces source ID, digest, history-limit and snapshot-size bounds. It rejects symbolic-link database paths and does not fetch remote sources or execute graph nodes.

The Reaper-native `semantic_store_decide` contract validates the versioned transaction request and returns COMMIT, NOOP or CONFLICT. It is the policy/admission layer; SQLite I/O, digest recomputation and locking remain in the Python host adapter until a native persistence backend is separately implemented.

## 6. Integration boundaries

- **Reaper compiler:** owns source meaning, Typed IR/MIR/CFG and graph projection. Automatic lowering of every source construct into SemanticGraph is not part of this increment.
- **Reaper tooling:** can persist validated graph snapshots and use history/invalidation for future IDE and analysis workflows.
- **Pytyliki:** remains the owner of bounded C11 processor kernels, measurements and device/memory mechanisms. Its PPF import report is lowered by Reaper; the explicit `lower_and_persist_processor_fabric(...)` adapter stores the validated graph only after source, generation, type, effect, ownership and topology checks. This change does not move DSP execution into Reaper or give it physical device access.
- **OPlague:** retains read-only hardware/driver evidence collection; no driver inspection is sent to this graph store implicitly.
- **SAM:** retains its own Reaper-authored merge policy and GitHub adapter; snapshot persistence is not an auto-merge side effect.
- **MEMENTO:** retains its task/memo/alert state and Capsule lifecycle. Semantic compiler snapshots are a separate data domain.
- **Ynifed Nexus:** can adopt the store later when it has a concrete need for durable query-plan provenance; its current data-language and archive contracts are unchanged.

No repository consumer is silently coupled to the store. A consumer must pass an explicit source identity, a verified source digest, a validated SemanticGraph and the revision it read.

## 7. Verification

Run the focused checks:

```sh
python -m pip install -e .
python -m reaper selfhost/semantic_store_contract_tests.rpr
python -m unittest discover -s tests -p "test_semantic_graph.py" -v
python -m unittest discover -s tests -p "test_semantic_impact.py" -v
python -m unittest discover -s tests -p "test_processor_fabric.py" -v
python -m unittest discover -s tests -p "test_semantic_store.py" -v
```

The tests cover strict graph decoding, round-trip serialization, commit/history, idempotence, stale-writer rejection, rollback, historical reads, dependency and explicit invalidation, label-only edits and persisted-payload corruption.

A passing storage test does not establish source-to-graph compiler lowering, complete affine or refinement typing, SMT proofs, effect-safe parallel execution, deterministic DSP scheduling, native ELF/PE emission or self-hosting parity. Those remain separate compiler/runtime gates.
