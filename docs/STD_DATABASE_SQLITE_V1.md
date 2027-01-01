# Reaper std.database SQLite layer v1

**Status:** implemented adapter/API source; compiler ownership/drop semantics remain a separate language milestone.

## Scope and ownership

This package provides Reaper source modules `std.database` and `std.database.ffi` over the system `libsqlite3` C ABI. The native boundary is deliberately specialized: opaque SQLite connection and statement pointers remain in `reaper/database.py`; Reaper programs receive checked handles and structured results, never raw pointers.

The API is not a general-purpose SQL server, ORM, network service or migration runner. It opens a locally available SQLite library and a caller-selected database path. Database access requires explicit host opt-in with `--allow-native-ffi`; without it, operations return `DB-FFI-DISABLED`.

## Import

Canonical names are resolved by the standard module loader and included in the Reaper wheel:

```reaper
import "std.database" as database
import "std.database.ffi" as sqlite_ffi
```

For environments using a source checkout, the facade files also live at `stdlib/database.rpr` and `stdlib/database.ffi.rpr`.

## API surface

| Reaper module | Operations |
|---|---|
| `std.database.ffi` | SQLite open/close, prepare, bind, step, column metadata/value access, finalize, reset, clear bindings, error message and change count |
| `std.database` | Connection lifecycle, prepared statements, parameterized exec/query, typed SQL values, row accessors, explicit and callback-managed transactions |

### Values and errors

- `SqlValue`: `Null`, `Int(Int64)`, `Float(Float64)`, `Text(String)`, `Blob(Array<UInt8>)`.
- `DbErrorKind`: `Connection`, `Query`, `Bind`, `Transaction`, `Decode`, `Closed`.
- Every fallible operation returns the Reaper `ResultValue` contract (`ok` / `err`), with stable `DB-*` error codes and bounded detail maps.
- SQL bools are not silently coerced to integers. Floating values must be finite. Text is UTF-8. BLOBs are copied bytes.

### Indexing

- `std.database.bind(statement, index, value)` uses a **zero-based** public parameter index.
- `std.database.ffi.bind_*(statement, index, value)` uses SQLite's **one-based** C API parameter index.
- Column indexes are **zero-based** in both facades.

### Resource lifetime

The native adapter finalizes each short-lived statement in the convenience `exec` / `query` calls. Explicit statements expose `finalize`; explicit connections expose `close`. The runtime also closes connections it opened when a Reaper program finishes. Connection close rolls back an unfinished transaction, finalizes live statements, and then calls `sqlite3_close_v2`. This adapter-level cleanup does not depend on language-level `Drop` support.

`SQLITE_TRANSIENT` is used for TEXT/BLOB binding so SQLite copies the supplied buffer before the FFI call returns. Result TEXT/BLOB values are copied while the current row is valid, before another `sqlite3_step`.

## Transactions

`database.transaction(connection, callback)` starts a deferred transaction. `database.transaction_immediate(connection, callback)` starts an immediate write transaction. The callback receives an opaque transaction handle. An `Ok` result commits; an `Err` result or a raised exception rolls back and returns a structured failure. Commit failure is returned and the adapter attempts rollback. Manual control is available via `begin_transaction`, `begin_immediate_transaction`, `commit`, and `rollback`.

Nested transactions are rejected in v1. Savepoints are not implemented.

## Resource and input limits

| Limit | v1 value |
|---|---:|
| SQL statement | 1 MiB |
| Individual bound TEXT/BLOB | 16 MiB |
| Individual result column | 16 MiB |
| Result row count | 100,000 |
| Total decoded result payload | 64 MiB |
| Result columns per row | 4,096 |
| Default busy timeout | 5,000 ms |

The prepared-statement API accepts one SQL statement at a time. Multiple statements must be prepared/executed separately. SQLite constraints, journal mode and filesystem durability depend on the linked SQLite build and selected database filesystem.

## Example

`examples/database_sqlite.rpr` exercises an in-memory table, parameterized insert including a BLOB, transaction rollback after an `Err`, row decoding and explicit close. `examples/database_sqlite_disabled.rpr` proves the opt-in boundary.

Run:

```sh
python -m reaper examples/database_sqlite.rpr --allow-native-ffi
python -m reaper examples/database_sqlite_disabled.rpr
python -m unittest tests.test_database tests.test_database_runtime -v
```

The Python-level adapter tests use the host's libsqlite3 and verify transactions, row types, binding indexes, read-only mode, statement lifecycle and resource cleanup. Runtime tests execute the Reaper example in both tree-walk and VM engines.

## Language-level limitations

The current Reaper compiler documentation describes typed `Result<T,E>` syntax as a partial frontend milestone and does not provide ownership/borrowing or deterministic language-level drop. This SQLite implementation therefore makes resource cleanup explicit in its Python-backed native adapter and Reaper program lifecycle. It does not claim that aggregate C ABI lowering or language-level RAII is implemented.

## Security and compatibility notes

- Only use a trusted system `libsqlite3` library selected by the host.
- The database path is explicit; the adapter does not search user directories or scan the filesystem.
- No SQL interpolation is provided; parameters must be bound.
- `SQLITE_OPEN_FULLMUTEX` is added to opened connections. The adapter serializes connection/statement operations with a re-entrant lock.
- Read-only opens are available using `open_readonly`.
- SQLite's own extension loading is not exposed.
