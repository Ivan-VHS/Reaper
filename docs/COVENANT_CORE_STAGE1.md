# Covenant Core Stage 1 — implementation report

**Status:** Partial source-layer increment; not production-ready  
**Target:** Reaper reference runtime, GitHub snapshot format  
**Review branch:** feat/covenant-core-stage1-panopticon

## Implemented

- Reaper .rpr module with deterministic entity IDs.
- Versioned positional entity representation and a documented schema.
- GitHub-only snapshot ingestion from an explicit JSON file.
- A strict Stage 1 language boundary: Reaper units are indexed; other languages are reported as unsupported.
- Lifecycle normalization with an explicit Unknown state.
- Required environment variable names only; secret values are not read or stored.
- Dependency edge extraction, missing-reference diagnostics and cycle detection without dropping cyclic edges.
- Stable-ID de-duplication, case-insensitive search and issue filtering.
- Optional durable, integrity-checked inventory snapshots through Reaper Capsule storage, with append/reload/verify conformance coverage.
- Reaper-only regression fixture and CI commands.
- Vision document and ADR explaining the architecture and capability boundary.

## Entity record layout v1

The Reaper runtime currently accepts positional records rather than object literals. The returned entity record therefore has this fixed index contract:

| Index | Field |
|---:|---|
| 0 | Stable ID: covenant://owner/repository/path |
| 1 | Extensible component kind |
| 2 | Repository owner |
| 3 | Repository name |
| 4 | Relative source path (slash-normalized, case-preserving) |
| 5 | Declared component version |
| 6 | Lifecycle: Alpha, Beta, Stable, Deprecated or Unknown |
| 7 | MCC contract reference, empty until governed |
| 8 | Observed dependency IDs |
| 9 | Language |
| 10 | Declared license |
| 11 | Build state |
| 12 | Documentation state |
| 13 | Required environment variable names only |
| 14 | Repository revision |

Input contract: [Panopticon snapshot JSON Schema](../schemas/covenant-panopticon-input.v1.schema.json). Owner and repository names are normalized case-insensitively; path case is preserved because case-distinct Git paths must not collide.

## Verification

Run from the Reaper repository root:

~~~sh
python -m reaper --check stdlib/covenant_core.rpr
python -m reaper --check examples/applications/covenant_core.rpr
python -m reaper --check tests/covenant_core_stage1.rpr
python -m reaper tests/covenant_core_stage1.rpr
python -m reaper --check tests/covenant_core_storage_stage1.rpr
python -m reaper --capsule-root build/covenant-core-capsules tests/covenant_core_storage_stage1.rpr
~~~

Expected final line:

~~~text
COVENANT_CORE_STAGE1:PASS
COVENANT_CORE_STORAGE_STAGE1:PASS
~~~

The Capsule test requires a writable, explicitly selected local root. CI uses a fresh temporary directory. CI runs the same Reaper checks on the pull request. A clean-environment CI pass is required before the increment may be treated as accepted.

## Not implemented

- Recursive local directory scanning and language/package manifest extractors.
- Authenticated GitHub API discovery, token scopes, pagination and repository revision fetch.
- Persistent embedded graph database, query indexes, WAL/MVCC, point-in-time history or database transaction/crash-recovery qualification. Capsule currently provides bounded atomic snapshots only.
- Event bus, immutable audit log and signed service identities.
- MCC, OpenAPI/schema extraction, consumer impact analysis and merge gates.
- Aether Query, IR, SQL adapters and PostgreSQL wire protocol.
- Covenant Studio or a web/desktop user interface.
- Health probes, GHOST/UNHEALTHY states, maintenance suppression or deployment packaging.
- Performance qualification for tens of thousands of entities.

These are explicitly unimplemented, not placeholders disguised as working features.

## Assumptions and risks

- A manifest is produced by a trusted, separately permissioned collector. This increment does not claim to produce that manifest.
- Snapshot freshness is taken from captured_at; a missing timestamp is unknown.
- The entity schema is positional to fit the current executable Reaper grammar. A named, versioned wire format is required before external clients depend on these index positions.
- The graph implementation is deliberately bounded and list-based. It is suitable for the Stage 1 fixture and small catalogues, not the requested tens-of-thousands scale.
- Execution currently relies on the Python reference runtime. Native C17 compatibility is not established.
- No repository changes occur as a side effect of the program.

## Next stage gate

Complete and test three separate host adapters: (1) read-only GitHub collector with least-privilege token handling and revision pinning; (2) durable embedded graph store with idempotent upserts, indexed search, WAL/MVCC and history (Capsule snapshots are not a substitute); (3) simple web read-only inventory surface. Then run clean-install, permission, secret-redaction, outage, restart and load tests. Only after that should Stage 1 be called production-ready.
