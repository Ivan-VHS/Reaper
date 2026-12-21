# IVHS Cloud Platform Host v1

**Reaper source:** `backend/cloud_platform.rpr`
**Host ABI:** `ivhs.cloud-host/v1`
**Edge ABI:** `ivhs.edge-handler/v1`
**Native host:** C11
**Status:** Reaper-owned catalogue and effect vocabulary; C11 MVP host implemented; full native Reaper lowering/dispatch remains a separate compiler milestone.

## Ownership

Reaper owns service semantics and policy: route names, capability names, effects, migration invariants and version compatibility. The C11 platform host owns all external effects: sockets, token authentication, tenant derivation, SQLite statements, object bytes, event writes and native module loading.

A `.rpr` declaration does not grant an ambient host capability. A request must authenticate, map to a tenant and pass its required scope before the C11 host executes the operation.

## Effect catalogue

| Effect | Required scope | Host operation |
|---|---|---|
| `cloud.db.read` | `read` | tenant-filtered record query |
| `cloud.db.write` | `write` | tenant-filtered record upsert/delete |
| `cloud.schema.migrate` | operator startup authority | trusted ordered migration runner |
| `cloud.storage.read` | `storage` | tenant-filtered object read |
| `cloud.storage.write` | `storage` | tenant-filtered object write |
| `cloud.events.read` | `read` | tenant-filtered event cursor read |
| `cloud.edge.invoke` | `functions` | named, preloaded C11 module invocation |

`admin` is an operator-managed convenience scope that implies the current scope set. It is not a separate tenant identity.

## Tenant identity invariant

The caller cannot provide `tenant_id` in a request and cannot override the tenant in query parameters. C11 derives tenant identity exclusively from the bearer token's configured record. Every record, object and event access binds that authenticated tenant in SQL.

## Migration invariant

Migrations use ordered `NNNN_name.sql` names. Applied migration IDs and checksums are kept in `_ivhs_migrations`. The host refuses startup when an already applied migration's contents have changed. The current FNV-1a 64-bit checksum is an accidental-drift detector, not cryptographic authenticity. Production migrations must be reviewed and pinned to a source commit; recovery is performed with a tested backup or a new compensating forward migration.

## Edge invariant

Edge modules export `ivhs_edge_handler_v1` from the C11 ABI. The host loads modules only from an operator-selected directory before serving requests. User-supplied data never becomes a shared-library path. The current modules are trusted native code in the server process and are not sandboxed; untrusted module execution is forbidden.

## Compiler/backend boundary

The catalogue is authored in Reaper source syntax. This release does not claim that the current C17 AOT backend can compile the complete module or that native Reaper code is directly invoked by the C11 host. The C11 host consumes the reviewed v1 contract. Later compiler integration must add typed host-call IR, effect verification, ABI lowering and the shared Reaper conformance gate before claiming end-to-end Reaper dispatch.
