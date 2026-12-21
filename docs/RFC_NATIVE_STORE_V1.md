# RFC: Native Store Intrinsics v1

- **RFC ID:** Pending assignment by the repository RFC index
- **Status:** Draft
- **Owner:** Reaper language, compiler and native runtime
- **Created:** 2026-12-05
- **Target release:** None; specification only
- **Affected contracts:** Reaper Semantic Core v1; System Intrinsic Backend v1; Reaper IR v1 and its future typed successor; Reaper System Runtime ABI v1; strict domain records v1; DABI64 v1; target capability manifests
- **Compatibility:** New contract

## Summary

This RFC specifies a bounded, host-owned SQLite storage domain for native Reaper applications. It defines twelve canonical `store.*` operations, a separately versioned `ReaperStoreHost v1` dispatch contract, deterministic payload schemas, explicit effects and capabilities, opaque database/statement handles, transaction-state rules, and a native conformance gate.

SQLite remains an adapter implementation detail. It is not added to the Reaper language core, compiler implementation, generic FFI surface, or SystemHost v1 operation table. The compiler resolves typed storage operations and emits calls to a versioned host contract; the embedding host decides whether the selected target is allowed to provide the SQLite adapter.

This RFC is a specification proposal. It does not claim that source-level `store.*` lowering, a native SQLite adapter, a vendored SQLite build, or native ledger/hexdump applications are implemented.

## Motivation and problem

The repository already has several relevant foundations:

- `include/reaper/system.h` defines `ReaperSystemHost v1` and filesystem operations, including open, read, write, seek, stat and close.
- `docs/SYSTEM_INTRINSICS_BACKEND_V1.md` registers `io.open/read/write/close` as SystemHost routes. That document explicitly separates a host-route declaration from source-level lowering and payload marshalling.
- `include/reaper/strict_types_v1.h` defines exact-width scalar aliases, borrowed `rpr_str` / `rpr_bytes` views, tagged `rpr_value`, `rpr_option`, and `rpr_result`.
- `include/reaper/dabi64.h` defines the 24-byte DABI64 value envelope and opaque handles.
- The native compiler pipeline verifies a bounded scalar/CFG subset, but its documented supported slice rejects function calls and text/aggregate emission.
- SQLite is already used by Python-owned repository services and application components, including the optional local backend. Those uses are not a source-level native `.rpr` storage API and do not establish native compiler parity.

The missing capability is therefore not “SQLite anywhere in the repository.” It is the end-to-end bridge from typed Reaper source to a bounded native storage host:

```text
.rpr store.* call
    -> typed intrinsic resolution
    -> verified IR host-call operation
    -> versioned store payload
    -> ReaperStoreHost v1
    -> SQLite adapter
    -> caller-owned scalar / text / byte result
```

A generic FFI call to SQLite would bypass the existing capability model, expose callback and pointer lifetimes, and make statement/database cleanup dependent on foreign conventions. A narrow adapter contract is safer, testable, and sufficient for file-backed CLI and ledger applications.

## Scope

### In scope

- The canonical `store.*` operation set in this RFC: exactly twelve operations.
- A new `ReaperStoreHost v1` ABI, separate from `ReaperSystemHost v1`.
- A bounded, little-endian payload format with no serialized native pointers.
- Host-owned opaque database and statement handles, including stale-handle rejection.
- Typed binding and caller-buffer column reads for SQLite scalar storage classes.
- Explicit host grants, target admission, effect checks, and read/write enforcement.
- Explicit transaction lifecycle and poisoned-transaction behavior.
- A SQLite reference adapter using a pinned amalgamation and reproducible build metadata.
- Positive, negative, differential, crash-recovery, and cross-host conformance requirements.
- Reaper-owned standard-library facade and target integration requirements.

### Out of scope

- Generic FFI, arbitrary `dlopen`, direct SQLite C API exposure, callbacks into Reaper, or raw `void *` values in source code.
- Heap allocation, garbage collection, ORM, connection pools, asynchronous cursors, or an implicit query-to-collection API.
- Multi-threaded use of one adapter instance or concurrent statement execution.
- A new SQL language, SQL parser in the Reaper compiler, or automatic SQL query construction.
- A claim that all `.rpr` functions, text values, aggregates, filesystem operations, or C17 runtime calls are already natively lowered.
- Changes to the existing SystemHost v1 or DABI64 v1 layouts.
- Changes to existing Python-owned SQLite services or their database files.

## Normative design

### 1. Ownership and dependency direction

The dependency direction is one-way:

```text
Reaper source / typed standard-library facade
                 |
                 v
       intrinsic resolver
                 |
                 v
      verified typed IR host call
                 |
                 v
       native runtime wrapper
                 |
                 v
         ReaperStoreHost v1
                 |
                 v
       platform-owned adapter
                 |
                 v
        SQLite amalgamation
```

Ownership is divided as follows:

| Concern | Owner |
|---|---|
| Source-level operation names, static types, effects and diagnostics | Reaper |
| Intrinsic registration and target/effect/capability resolution | Reaper compiler |
| Verified host-call operation and source provenance | Reaper IR contract |
| Payload schema and StoreHost dispatch ABI | Reaper |
| Database paths, policy roots, grants, handle table and SQLite connection lifetime | Embedding host / platform adapter |
| SQLite compilation, configuration, limits and C API calls | SQLite adapter |
| Platform admission and DAK-specific grants | DAK loader/host policy |

SQLite is not linked into the Reaper compiler. The compiler knows the StoreHost contract, not SQLite implementation details.

The SQLite adapter must not call back into Reaper source execution. It must not retain any payload pointer after its dispatch call returns.

### 2. Canonical operation catalog

The v1 catalog contains exactly these twelve canonical names. Operation IDs are scoped to the StoreHost namespace and do not alter SystemHost operation IDs.

| ID | Canonical name | StoreHost operation | Effect | Compile-time capability gate | Host-side permission |
|---:|---|---|---|---|---|
| 1 | `store.open` | `DB_OPEN` (`0x9001`) | `db, io` | `db.handle` | handle grant plus requested open mode |
| 2 | `store.close` | `DB_CLOSE` (`0x9002`) | `db` | `db.handle` | valid database handle |
| 3 | `store.exec` | `DB_EXEC` (`0x9003`) | `db, io` | `db.handle, db.write` | database write grant |
| 4 | `store.prepare` | `DB_PREPARE` (`0x9004`) | `db` | `db.handle` | valid database handle |
| 5 | `store.bind` | `DB_BIND` (`0x9005`) | `db` | `db.handle` | valid statement handle |
| 6 | `store.step` | `DB_STEP` (`0x9006`) | `db, io` | `db.handle` | adapter checks read/write permission for the prepared statement |
| 7 | `store.column` | `DB_COLUMN` (`0x9007`) | `db` | `db.handle` | adapter checks permission and current-row lifetime |
| 8 | `store.finalize` | `DB_FINALIZE` (`0x9008`) | `db` | `db.handle` | valid statement handle |
| 9 | `store.tx_begin` | `DB_TX_BEGIN` (`0x9009`) | `db, io` | `db.handle, db.write` | database write grant |
| 10 | `store.tx_commit` | `DB_TX_COMMIT` (`0x900A`) | `db, io` | `db.handle, db.write` | database write grant |
| 11 | `store.tx_rollback` | `DB_TX_ROLLBACK` (`0x900B`) | `db, io` | `db.handle, db.write` | database write grant |
| 12 | `store.changes` | `DB_CHANGES` (`0x900C`) | `db` | `db.handle` | valid database handle; reports only the connection's last write count |

The numeric IDs above are stable within `ReaperStoreHost v1`. They are not SystemHost IDs and must never be passed to `reaper_system_invoke`.

`store.open` accepts only these mode bits: `REAPER_STORE_OPEN_READ_ONLY` (`1`), `REAPER_STORE_OPEN_READ_WRITE` (`2`), and `REAPER_STORE_OPEN_CREATE` (`4`). Exactly one of READ_ONLY and READ_WRITE is required; CREATE is valid only with READ_WRITE. Unknown bits and all other combinations are rejected. The host may further deny creation even when the mode is valid.

`store.step` is intentionally classified dynamically by the host. A prepared statement can be read-only or mutating, and the SQL text need not be statically known to the compiler. The intrinsic resolver checks the declared `db` effect and the `db.handle` authority needed to enter the adapter. The adapter then checks the database handle's open mode and host grants against SQLite's prepared-statement classification before executing it. It must not infer permission from source text alone.

`store.exec` and transaction-control operations have an unconditional write effect and therefore require both the compile-time `db.write` capability and the runtime host's write grant.

### 3. Source-level surface

The canonical facade names are:

- `store.open(path, mode)`
- `store.close(db)`
- `store.exec(db, sql)`
- `store.prepare(db, sql)`
- `store.bind(stmt, index, value)`
- `store.step(stmt)`
- `store.column(stmt, index, buffer)`
- `store.finalize(stmt)`
- `store.tx_begin(db)`
- `store.tx_commit(db)`
- `store.tx_rollback(db)`
- `store.changes(db)`

The intended facade is `stdlib/store.rpr`, following the existing system-library ownership pattern. The canonical names above are the intrinsic registry names; a library wrapper may expose source-level `craft` functions without creating a second intrinsic catalog.

This RFC does not silently extend the accepted grammar. The current Semantic Core describes `craft`, calls and imports, but the native pipeline explicitly documents that function/call lowering is not yet supported. Before native `store.*` calls can be advertised, the implementation must prove that the parser, name resolver and native lowering accept the chosen facade form. If qualified source calls are not accepted by the current grammar, use explicit standard-library exports and an exact resolver mapping; do not add an undocumented token or parser shortcut.

#### Source-level result types

The intended signatures are:

| Operation | Intended result |
|---|---|
| `store.open` | `Result<DbHandle, DbError>` |
| `store.close` | `Result<Unit, DbError>` |
| `store.exec` | `Result<Unit, DbError>` |
| `store.prepare` | `Result<StmtHandle, DbError>` |
| `store.bind` | `Result<Unit, DbError>` |
| `store.step` | `Result<Option<Row>, DbError>` |
| `store.column` | `Result<Value, DbError>` |
| `store.finalize` | `Result<Unit, DbError>` |
| `store.tx_begin` | `Result<Unit, DbError>` |
| `store.tx_commit` | `Result<Unit, DbError>` |
| `store.tx_rollback` | `Result<Unit, DbError>` |
| `store.changes` | `Result<i64, DbError>` |

The source type checker must validate exact arity and exact argument types. It must not insert implicit numeric, string, or handle conversions. `Result`, `Option`, and `Value` must be connected to the compiler's canonical typed-value model before this surface can be called native.

A `Row` is a borrowed cursor state, not a heap-allocated collection. It is valid only until the next `store.step`, `store.finalize`, or `store.close` on its owning database. Column values are copied into caller-owned storage; no SQLite-owned pointer is exposed.

### 4. StoreHost ABI v1

Add a separate public header at `include/reaper/store.h`. The ABI follows the validation and dispatch pattern of `ReaperSystemHost v1`, but has an independent version, operation namespace, status namespace and capability mask.

The normative shape is:

```c
#define REAPER_STORE_ABI_VERSION 1U
#define REAPER_STORE_MAX_PAYLOAD_BYTES (1024U * 1024U)

#define REAPER_STORE_CAP_DB_HANDLE (UINT64_C(1) << 0)
#define REAPER_STORE_CAP_DB_READ   (UINT64_C(1) << 1)
#define REAPER_STORE_CAP_DB_WRITE  (UINT64_C(1) << 2)
#define REAPER_STORE_CAP_KNOWN_MASK \
    (REAPER_STORE_CAP_DB_HANDLE | REAPER_STORE_CAP_DB_READ | \
     REAPER_STORE_CAP_DB_WRITE)

typedef int (*ReaperStoreDispatch)(
    void *context,
    uint32_t operation,
    const void *input,
    size_t input_size,
    void *output,
    size_t output_capacity,
    size_t *output_size
);

typedef struct {
    uint32_t abi_version;
    uint32_t struct_size;
    uint64_t granted_capabilities;
    void *context;
    ReaperStoreDispatch dispatch;
} ReaperStoreHost;
```

The published header must also define stable StoreHost status codes, operation descriptors, validation/invoke functions, and C/C++ layout assertions. The exact status values are reserved for the implementation PR and must be fixed before the first implementation is merged.

The host must reject:

- null host, missing dispatch function, unsupported ABI version, or undersized struct;
- unknown capability bits or an invalid capability combination;
- unknown operation IDs;
- missing required capabilities;
- payloads larger than `REAPER_STORE_MAX_PAYLOAD_BYTES`;
- non-zero reserved fields;
- malformed lengths, integer overflow in offset/length calculations, and truncated payloads;
- invalid, stale, closed, cross-host, or wrong-kind handles.

As with SystemHost, Reaper performs generic ABI validation and the adapter performs operation-specific validation. The adapter is a trusted platform boundary; it must not retain input or output pointers after dispatch returns.

### 5. Payload encoding

StoreHost payloads are byte sequences, not raw C struct images. All integer fields are fixed-width little-endian values. Each operation begins with:

| Field | Width | Meaning |
|---|---:|---|
| `payload_version` | u32 | Must equal 1 |
| `payload_size` | u32 | Total payload bytes, including header |

Operation-specific fixed fields follow the header. Variable text or byte data follows the fixed fields and is addressed by an explicit byte length. Payloads contain no native pointers, compiler slot IDs, C enums, compiler-private objects, or implicit NUL terminators. Reserved fields must be zero.

For the in-process native adapter, a wrapper may construct these byte sequences in caller-owned temporary storage. A DABI64 module receives typed `ReaperDabi64Value` arguments and converts them into the same canonical operation values; it must not reinterpret a pointer-bearing C struct as a portable wire message.

#### Operation payloads

| Operation | Request fields after the common header | Response fields |
|---|---|---|
| `DB_OPEN` | `mode:u32, path_len:u32, path[path_len]` | `status:i32, db_handle:u64` |
| `DB_CLOSE` | `db_handle:u64` | `status:i32` |
| `DB_EXEC` | `db_handle:u64, sql_len:u32, sql[sql_len]` | `status:i32, changes:i64` |
| `DB_PREPARE` | `db_handle:u64, sql_len:u32, sql[sql_len]` | `status:i32, stmt_handle:u64, column_count:u32, bind_parameter_count:u32` |
| `DB_BIND` | `stmt_handle:u64, parameter_index:u32, value_kind:u32, value_length:u32, value_payload` | `status:i32` |
| `DB_STEP` | `stmt_handle:u64` | `status:i32, step_state:u32, column_count:u32` |
| `DB_COLUMN` | `stmt_handle:u64, column_index:u32, output_capacity:u32` | `status:i32, value_kind:u32, value_length:u32, scalar_bits:u64, copied_value_bytes` |
| `DB_FINALIZE` | `stmt_handle:u64` | `status:i32` |
| `DB_TX_BEGIN` | `db_handle:u64` | `status:i32` |
| `DB_TX_COMMIT` | `db_handle:u64` | `status:i32` |
| `DB_TX_ROLLBACK` | `db_handle:u64` | `status:i32` |
| `DB_CHANGES` | `db_handle:u64` | `status:i32, changes:i64` |

The implementation may split the column scalar and copied-byte response into a fixed header plus trailing data, but the published schema must define exactly one canonical encoding and reject ambiguous lengths. The output buffer capacity is supplied separately to dispatch and must be checked before any copy.

The following constants are normative:

- Total request and response payload size: at most 1 MiB.
- Single SQL statement text: at most 1 MiB, including its encoded bytes.
- Single text/blob value: at most 1 MiB.
- Result column count: at most 64.
- Bind parameter count: at most 256.
- A step returns at most one row; no row array is materialized.
- No payload is silently truncated. Insufficient output capacity returns a stable limit/buffer error and reports the required size without writing past the caller's buffer.

The exact numeric values of the StoreHost status enum must be committed with the header and conformance vectors. A host must not leak raw SQLite numeric result codes as the public ABI contract; it maps them to the bounded StoreHost status domain and may provide a bounded diagnostic detail string.

### 6. Value mapping and ownership

Store binding supports only values with a defined v1 mapping:

| Reaper value | SQLite storage class | Rule |
|---|---|---|
| `nothing` / null | NULL | No payload bytes |
| `bool` | INTEGER | Exactly 0 or 1 |
| `i64` | INTEGER | Exact signed 64-bit value |
| finite `f64` | REAL | Reject NaN and infinities |
| `text` | TEXT | Valid UTF-8; explicit byte length; embedded NUL rejected |
| `bytes` | BLOB | Exact byte sequence |

Unsigned values are not silently narrowed into SQLite's signed INTEGER storage class. A caller must perform an explicit checked conversion or encode the value as bytes/text. Unsupported runtime tags fail with a typed error.

For `store.bind`, text and byte inputs are borrowed only for the duration of the dispatch call. The adapter must use SQLite's copy-on-bind behavior (equivalent to `SQLITE_TRANSIENT`) or copy into adapter-owned bounded storage before returning. It must not retain a Reaper pointer.

For `store.column`, integer, real and null values are returned as typed scalars. TEXT and BLOB values are copied into the caller-provided output buffer. The adapter must not return the raw pointer from `sqlite3_column_text` or `sqlite3_column_blob`. A value that exceeds the caller's capacity fails without partial success. A TEXT result must pass UTF-8 and embedded-NUL validation before it is surfaced as Reaper `text`.

SQLite storage classes are not automatically coerced to a requested Reaper type. The column result reports its actual storage class. Any conversion belongs in an explicit, checked standard-library operation.

### 7. Handle lifecycle and linear-use analysis

Database and statement handles are opaque 64-bit values owned by one StoreHost instance. The adapter maintains the authoritative handle table, handle kind, database/statement parent relation, generation, open mode and lifecycle state.

- A handle is valid only for the StoreHost instance that created it.
- A stale generation, wrong handle kind, closed handle, or handle from another host instance is rejected.
- Closing a database invalidates its handle and is forbidden while any statement handle remains live.
- Finalizing a statement consumes its handle.
- A finalized statement cannot be stepped, rebound, read, or finalized again.
- A statement cannot outlive its owning database.
- The adapter must finalize remaining native statements and roll back active SQLite transactions on host teardown, while still reporting leaked source handles in debug/conformance builds.

The compiler must not claim a general linear/affine type system. The v1 source checker implements a conservative CFG resource analysis for local Store handles only:

1. Successful `store.open` introduces one live database resource. An `err` result introduces no handle.
2. Successful `store.prepare` introduces one live statement resource parented by its database. An `err` result introduces no statement handle.
3. `store.finalize` consumes a live statement; `store.close` consumes a live database.
4. A use is valid only on paths where the handle is live and of the expected kind.
5. A database may be closed only after all child statements have been finalized.
6. Every function exit, early return, and loop exit reachable after successful acquisition must have consumed the corresponding handle exactly once.
7. A merge is accepted only when the resource states agree on every incoming path. If the current CFG cannot prove safe cleanup, the compiler rejects the program rather than assuming cleanup.
8. Handles may not be copied into collections, returned, captured, stored in records, or aliased through unverified calls in this first slice. Passing a handle to a known Store facade operation is a borrow that does not transfer ownership.

This analysis is intentionally smaller than a borrow checker. It is a fail-closed rule for the initial bounded application slice, not a proof of arbitrary pointer or resource safety.

### 8. SQLite adapter profile

The reference adapter is `src/store_sqlite_host.c` and uses a vendored SQLite amalgamation. The exact upstream version and SHA-256 must be pinned in the repository's dependency/toolchain lock in the implementation PR. This RFC does not guess or pre-approve a version or checksum.

The adapter profile is:

- SQLite is compiled as a host implementation dependency, not included in the Reaper compiler.
- `SQLITE_THREADSAFE=0` is permitted only while the StoreHost instance is single-thread-dispatch. Concurrent calls into one instance are unsupported and must be serialized or rejected by the embedding host.
- `SQLITE_OMIT_LOAD_EXTENSION` is required; extension loading is unavailable.
- `SQLITE_DQS=0` is required.
- SQLite length, SQL length, column-count and variable-count limits are set no higher than the StoreHost limits in this RFC.
- Database file paths are resolved and authorized by the host. The adapter must not accept a path that escapes the host's configured storage root.
- Read-only open mode must be enforced by SQLite open flags and by the adapter's per-handle permission state.
- The adapter enables foreign-key enforcement and configures WAL and full synchronous durability for persistent file-backed databases unless a target-specific storage profile explicitly documents a stricter or unavailable mode.
- Journal mode, synchronous mode, extension policy, VFS selection and other security-sensitive PRAGMAs are adapter-owned. Source SQL cannot override those settings.
- The adapter rejects transaction-control SQL, attach/detach, extension-loading attempts, and PRAGMAs outside an explicit implementation-owned allowlist. The allowlist must be versioned and covered by negative tests.
- SQL preparation accepts exactly one statement. Trailing whitespace and comments may follow; a second statement is rejected.
- `store.exec` accepts only a single non-row-producing statement. Queries and statements whose results must be inspected use prepare/bind/step/column.
- Application-supplied values must use `store.bind`; they must not be interpolated into SQL text. Binding protects value positions, not table names, column names, SQL keywords, or other SQL syntax fragments.
- SQLite errors are mapped to stable StoreHost errors; raw SQLite pointers and unbounded engine error strings do not cross the ABI.

The host owns path policy, database creation permission, maximum open database/statement handles, and the lifetime of the StoreHost instance. Reaper source code cannot grant itself a filesystem root or database capability.

### 9. Transaction semantics

The adapter tracks each database handle with one of these states:

| State | Meaning | Allowed operations |
|---|---|---|
| `IDLE` | No explicit transaction is active | begin, prepare, bind, step, exec, changes, close (after statements finalize) |
| `ACTIVE` | An explicit transaction is active and healthy | normal operations, commit, rollback |
| `POISONED` | A Store operation failed while an explicit transaction was active | rollback only, plus non-mutating diagnostics |
| `CLOSED` | Database handle consumed | none |

Rules:

- `store.tx_begin` starts one explicit write transaction using the adapter's selected SQLite transaction mode. Nested transactions are rejected in v1.
- A failure from a Store operation while the explicit transaction is active transitions the database handle to `POISONED`. The failure is returned to the caller; subsequent writes and `store.tx_commit` are rejected until rollback.
- `store.tx_commit` is valid only in `ACTIVE`. A commit attempt in `POISONED` fails with a stable transaction-poisoned status.
- `store.tx_rollback` is valid in `ACTIVE` or `POISONED`; on success it returns the handle to `IDLE`.
- Closing a database with an active or poisoned transaction is rejected; the caller must explicitly roll back. Host teardown still performs a defensive rollback.
- SQL `BEGIN`, `COMMIT`, `END`, `ROLLBACK`, and `SAVEPOINT` statements are not permitted through `store.exec` or prepared statements. The explicit StoreHost operations own transaction state.
- A successful `store.tx_commit` is the only source-level acknowledgement that the transaction has committed. A failed commit is not reported as success and leaves the handle requiring rollback or host recovery according to the mapped SQLite status.
- `store.changes` reports the affected-row count from the most recent successful write statement on that connection. It is not a durable audit log and is invalidated by a subsequent write operation.

The existing [Transactional Runtime Contract](TRANSACTIONAL_RUNTIME.md) describes an in-memory host transaction API and its poisoned-until-rollback behavior. This RFC reuses that failure-containment principle; it does not claim that the existing Python transaction API is the implementation of native SQLite transactions.

### 10. DABI64 and DAK target route

The DABI64 module name is:

```text
reaper.store.sqlite.v1
```

A DABI64 implementation exports the existing `reaper_dabi64_module_v1()` descriptor. Its arguments use the existing `ReaperDabi64Value` kinds for UTF-8, bytes, integers and opaque handles. DABI64 v1 has no dedicated F64 kind; the module transports an F64 bind payload as exactly eight little-endian IEEE-754 bytes using the BYTES kind plus the Store operation's explicit value-kind tag. It must preserve the same operation semantics, limits, errors and ownership rules as the StoreHost v1 path.

DABI64 v1's `ReaperDabi64HostV1` does not contain a capability mask. This RFC therefore does not claim that DABI64 host validation alone authorizes database access. The DAK loader/host adapter must perform a separate, explicit capability-admission check for `db.handle`, `db.read` and `db.write` before exposing the module to a program. The grant must be bound to the module/instance and must not be inferred from a successful DABI64 ABI handshake.

No change to `include/reaper/dabi64.h` is required by this RFC. Any future DABI64 capability-envelope change must be a separate versioned contract with DAK review.

Freestanding targets without the StoreHost/SQLite provider reject `store.*` at target resolution with a stable unsupported-target diagnostic. They must not fail later through an unresolved SQLite symbol.

### 11. Diagnostics and determinism

The compiler must preserve source identity and the current supported span representation. It must not fabricate canonical UTF-8 byte offsets from code-point spans; byte-span migration remains governed by the compiler pipeline contract.

The following diagnostic assignments are proposed for the Store integration. They become stable only when the implementation and negative fixtures land together.

| Code | Trigger |
|---|---|
| `RPR-E3301` | Store intrinsic is unavailable for the selected target profile |
| `RPR-E3302` | Required `db` effect or declared `db.handle` capability is absent |
| `RPR-E3303` | Store intrinsic arity or exact argument type is invalid |
| `RPR-E3310` | A database handle remains live on a reachable function exit |
| `RPR-E3311` | A statement handle remains live on a reachable function exit |
| `RPR-E3312` | Use-after-close, use-after-finalize, double-consume, or wrong handle kind |
| `RPR-E3313` | Database close is reachable while a child statement remains live |
| `RPR-E3314` | Handle aliasing, return, capture, or storage is outside the verified v1 ownership subset |
| `RPR-E3320` | Bind value has no exact v1 SQLite mapping |
| `RPR-E3321` | A statically known bind index is outside the prepared statement parameter count |

Runtime StoreHost statuses are distinct from compiler diagnostics. They cover ABI mismatch, invalid payload, access denied, limit exceeded, invalid/stale handle, SQL failure, insufficient output capacity, poisoned transaction and host contract violation. The implementation PR must publish exact enum values and mapping tests before claiming ABI v1 stability.

Determinism requirements:

- operation IDs, payload versions, capability bits, value tags and diagnostic codes are fixed;
- payload validation order is fixed: common header, exact size, reserved fields, operation arity/lengths, handle validity, permissions, then SQLite dispatch;
- all offsets and length arithmetic use checked operations;
- diagnostics and public errors use stable status categories; raw SQLite messages may appear only as bounded optional detail and must not be used as golden equality;
- row order is the order defined by SQL; the adapter does not invent ordering for queries without `ORDER BY`;
- the build locks the exact SQLite source revision and compile-time options.

### 12. Compatibility and migration

This is a new, opt-in contract. It does not change the semantics of existing programs and does not change the ABI of SystemHost v1, DABI64 v1, or strict domain records v1.

Compatibility rules:

- Existing Python-owned SQLite databases and repository services remain unchanged.
- Existing `io.*` names continue to route through SystemHost v1; StoreHost is not a replacement for filesystem I/O.
- Existing 51-entry intrinsic catalogue remains compatible. Store registration is an additive, separately versioned domain extension; the implementation must not renumber existing intrinsic IDs or change existing descriptors.
- A compiler that does not implement StoreHost v1 rejects `store.*` explicitly.
- A target without a matching provider rejects the operation at target resolution.
- Payload version mismatch is rejected; no adapter guesses an older or newer structure.
- Future changes to payload layout, handle semantics, transaction semantics, or value tags require StoreHost v2 or an explicitly versioned compatible extension. Unknown fields and tags fail closed.

The standard-library facade is not a promise of native availability. Feature documentation must distinguish the facade specification, resolver implementation, host ABI, SQLite adapter, and end-to-end program evidence as separate maturity rows.

### 13. Alternatives considered

**Generic FFI to SQLite.** Rejected. It would expose raw pointers, callback lifetimes and SQLite-specific ownership, bypass the explicit intrinsic and host-capability gates, and make the compiler responsible for a foreign C API.

**Reuse SystemHost filesystem operation IDs.** Rejected. Filesystem handles and database/statement lifecycles have different state, error and transaction semantics. Adding database operations to the filesystem namespace would conflate unrelated contracts and risk existing ABI compatibility.

**Implement SQL in the compiler.** Rejected. SQL parsing, execution, storage and recovery belong to the adapter. The compiler needs only typed operation signatures and validated payload construction.

**Return a full row collection.** Rejected for v1. It implies heap ownership, allocation policy, collection quotas and lifetime complexity. One-row stepping and caller-owned column buffers are bounded and fit the existing loop/Option direction.

**Expose SQLite-owned column pointers.** Rejected. Those pointers are invalidated by later SQLite calls and conflict with the repository's borrowed-view and no-retention boundary. StoreHost copies values into caller buffers.

**Depend on an existing Python SQLite service.** Rejected for the native application path. That would preserve a Python runtime dependency and would not establish native Reaper application execution. Existing Python SQLite services remain valid within their current ownership boundary.

### 14. Implementation and conformance

Implementation must proceed as vertical slices. Each implementation PR updates its feature status and adds positive and negative conformance evidence in the same change.

#### Prerequisite gates

| Gate | Required work | Acceptance evidence |
|---|---|---|
| A — Functions and calls | Typed function signatures, parameter slots, call lowering, return checking and bounded call depth | Function/call corpus; recursive and mutually recursive cases; exact type/arity failures; reference differential run; C17 compile on GCC, Clang and MSVC |
| B — Native values and buffers | Text/bytes lowering, caller-owned `Buffer<N>`, bounded string helpers, tagged result/option values, text emission | Empty/multibyte UTF-8 cases; capacity boundaries; checked slice/concat; layout assertions; no implicit heap |
| C — Filesystem bridge | Versioned FS payloads and source lowering from `io.*` to existing SystemHost v1 | Native hexdump fixture; binary read/write parity; host capability denial |
| D — StoreHost and SQLite | StoreHost header/validator, payload encoder, intrinsic domain, handle analysis, SQLite adapter and facade | All twelve operations; read/write permission checks; transaction poison/rollback; bind/column limits; crash recovery; SQL policy negatives |
| E — Native ledger application | Native CSV import, schema setup, parameterized inserts, aggregate query and report | Clean native build and execution against fixture databases; reference differential; no Python runtime dependency on the native path |

A/B/C are compiler/runtime prerequisites for the complete application path. The StoreHost ABI and adapter design may be developed independently of filesystem source lowering, but the end-to-end ledger acceptance gate requires both C and D.

#### Required repository artifacts

- `include/reaper/store.h` — StoreHost v1 public ABI.
- `spec/store_payloads.v1.md` and machine-readable schema — canonical payload layouts and validation rules.
- `src/runtime_store.c` — bounded Reaper-side wrappers and payload marshalling.
- `src/store_sqlite_host.c` — SQLite reference adapter.
- `vendor/sqlite/` — pinned amalgamation with upstream version, source URL, license notice and SHA-256 in the dependency lock.
- `stdlib/store.rpr` — Reaper-authored facade and exact intrinsic mappings.
- `conformance/native-store/` — positive/negative vectors and index.
- `tests/native_store/` — host ABI, adapter, handle and crash-recovery tests.
- `examples/native/hexdump.rpr` and `examples/native_ledger/` — vertical application evidence.

Paths above are intended destinations; they are not claims that these artifacts exist today.

#### Required negative vectors

At minimum, the corpus must prove rejection of:

- missing `db` effect or `db.handle` declaration;
- missing runtime `DB_HANDLE`, `DB_READ` or `DB_WRITE` grant;
- read-only database used for mutation;
- invalid mode bits, non-zero reserved fields, invalid UTF-8 SQL, embedded NUL, truncated payload and oversized lengths;
- multi-statement SQL, transaction-control SQL through `exec`, forbidden PRAGMAs and extension-loading attempts;
- wrong-kind, stale, closed, cross-host and double-consumed handles;
- database close before statement finalization;
- use-after-finalize and use-after-close;
- any path that exits with a live database or statement handle;
- out-of-range bind index, unsupported value tag, non-finite float, and output buffer too small for a TEXT/BLOB column;
- commit on a poisoned transaction and close with an active transaction;
- `store.*` on a target with no StoreHost provider.

#### Required positive and recovery vectors

- Open read-only and read-write databases under separate grants.
- Prepare SELECT, bind each supported value tag, step through rows, copy scalar/TEXT/BLOB/NULL columns, finalize and close.
- Execute one non-row-producing DDL or DML statement and validate `store.changes`.
- Begin, commit and rollback explicit transactions.
- Inject a statement failure inside a transaction, prove that commit is refused while poisoned, then roll back and continue.
- Terminate a child process during an uncommitted write, reopen the database, run SQLite integrity validation, and prove that previously committed state survives while the incomplete transaction is absent.
- Pass SQL metacharacters and quote sequences as bound data and prove that they remain values rather than SQL syntax. This test does not claim that concatenating untrusted text into SQL is safe.
- Compare ledger output against the reference implementation over fixed CSV and database fixtures.

#### CI and acceptance commands

The implementation PR must add named CTest and/or repository verification targets for the StoreHost ABI, SQLite adapter and native conformance suites. It must also run the existing repository gate:

```sh
make verify-all
```

Required compiler coverage is GCC, Clang and MSVC for the C17 adapter/runtime code. AddressSanitizer and UndefinedBehaviorSanitizer are required where supported. The DAK target additionally requires a DABI64 module admission test proving that missing database grants fail before module invocation.

The StoreHost v1 contract may be marked **IMPLEMENTED** only when gate D passes. The native ledger path may be marked **IMPLEMENTED** only when gate E passes. Until then, feature documentation must say **SPECIFICATION** or **PARTIAL** and must not claim native SQLite support.

### 15. Security and resource model

- Source declarations and intrinsic resolution requests never grant host authority.
- Compiler-time effect/capability validation and runtime StoreHost grants are independent gates.
- The host owns the allowed storage root, canonical path resolution, creation policy and database file permissions.
- The adapter enforces per-database read-only/read-write mode in addition to the host's global grant.
- No raw SQLite pointer, allocator callback, VFS object, function pointer or extension handle crosses into Reaper source.
- No dynamic allocation is exposed to source code. Adapter-internal allocations are bounded by configured SQLite limits and host resource quotas.
- Database and statement handle counts are bounded by host configuration; limits are mandatory and must be visible in the target profile.
- Payload, SQL, text/blob, column and bind counts are bounded as specified above.
- One StoreHost instance is single-thread-dispatch in v1; callers must not race calls or share a statement across threads.
- SQLite extensions, arbitrary VFS loading, attach/detach and source-controlled journal/synchronous configuration are disabled.
- SQL parameters are bound as values; identifiers and SQL syntax are not parameterizable and must not be built from untrusted input.
- Errors are mapped to bounded typed statuses; no unbounded error payload or host filesystem detail is emitted to an untrusted caller.
- Host teardown invalidates all handles, finalizes statements and rolls back unfinished transactions.

### 16. Rollback

The RFC is additive and opt-in. Before StoreHost v1 is accepted, rollback consists of removing the draft RFC and its documentation index entry.

After implementation, rollback is performed by disabling the StoreHost provider and removing the target capability grant. Reaper source that requests `store.*` must then fail closed at target resolution. Existing SystemHost filesystem operations and Python-owned SQLite services remain unaffected.

No persisted database file is rewritten or migrated merely because the compiler, adapter or capability provider is disabled. Schema migrations performed by applications remain application-owned and must use their own versioned migration policy.

### 17. Open questions

1. **RFC registry owner:** assign the final RFC number when the repository establishes or confirms a numbered RFC index.
2. **SQLite revision:** select and audit the exact upstream amalgamation at implementation time; record source URL, version, license notice and SHA-256 in the dependency lock.
3. **DAK admission envelope:** DAK maintainers must choose the existing target-manifest location for the `db.handle/db.read/db.write` grant. This RFC does not change DABI64 v1 to carry that grant.
4. **PRAGMA allowlist:** the implementation PR must propose the minimal exact allowlist, or keep all source-issued PRAGMA statements rejected. The host's mandatory safety PRAGMAs remain adapter-owned.

No implementation or release claim is authorized by this Draft. Acceptance requires review by Reaper maintainers and the affected DAK / Repository OS contract owners.
