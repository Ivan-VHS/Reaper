# Native SQLite database facade v1

**Status:** implemented native C host-library surface; Reaper source-language integration remains a separate compiler milestone.  
**Public header:** include/reaper/database.h  
**Implementation:** src/database.c  
**Build target:** reaper_std_database

## Scope and maturity boundary

This change adds a small, versioned C ABI facade over libsqlite3. It provides a usable host-side database library for native C consumers and a stable target for the future Reaper std.database.ffi / std.database modules.

It does **not** yet mean that .rpr source files can import the module or directly invoke SQLite. The current Reaper AOT compiler emits a checked C17 subset and does not yet lower general module imports, extern "C" declarations, generic Result<T, E> values, opaque pointer types, or native Drop/ownership semantics. Linking a library is necessary infrastructure, not a substitute for those language features.

## C ABI

The public header exposes opaque handles:

- ReaperDb — connection;
- ReaperDbStmt — prepared statement;
- ReaperDbTransaction — managed transaction;
- ReaperDbRow — an owned snapshot of one result row.

All calls return ReaperDbStatus and can populate a bounded ReaperDbError containing the wrapper status, SQLite result code and diagnostic. SQLite implementation structs are not exposed.

ReaperDbValue supports NULL, Int64, Float64, UTF-8 text bytes and binary BLOB bytes. Text and BLOB parameters use explicit byte lengths. Non-finite floating-point inputs are rejected.

Public parameter and column indices are zero-based. The facade translates parameter indices to SQLite's one-based indexing internally.

## Ownership and lifetime rules

- reaper_db_close refuses to consume a connection while prepared statements or a managed transaction remain active.
- reaper_db_stmt_finalize consumes the statement handle, including when SQLite reports a prior execution error.
- reaper_db_transaction_commit and reaper_db_transaction_rollback consume the transaction handle only when the corresponding SQLite operation succeeds.
- reaper_db_transaction_destroy attempts rollback. If rollback fails, the handle remains live so the caller can inspect the failure and retry.
- Each returned ReaperDbRow owns copies of column names and TEXT/BLOB data. Those bytes remain valid until reaper_db_row_free, independently of the next statement step or statement finalization.
- Text and BLOB parameters are bound with SQLITE_TRANSIENT, so SQLite copies the caller's bytes before the bind call returns.
- Transaction-control SQL (BEGIN, COMMIT, ROLLBACK, SAVEPOINT, RELEASE) is denied through ordinary prepared statements. Transactions are controlled through the managed transaction API, preventing the wrapper's lifetime state from becoming detached from SQLite's state.
- Callers must serialize operations on a single wrapper connection. The underlying SQLite handle is opened with SQLITE_OPEN_FULLMUTEX, but the facade's own handle counters are not a concurrent-use API.

reaper_db_prepare accepts exactly one non-empty SQL statement. It rejects embedded NUL bytes and trailing executable SQL. Values must be supplied through bound parameters; do not concatenate untrusted text into SQL.

## Transactions

The API supports DEFERRED, IMMEDIATE and EXCLUSIVE modes. A transaction is explicit:

    ReaperDbTransaction *tx = NULL;
    ReaperDbError error;

    if (reaper_db_transaction_begin(
            db, REAPER_DB_TRANSACTION_IMMEDIATE, &tx, &error) != REAPER_DB_OK) {
        /* inspect error */
    }

    /* Prepare and execute parameterized statements here. */

    if (reaper_db_transaction_commit(&tx, &error) != REAPER_DB_OK) {
        /* tx remains available for rollback/retry */
    }

For scope-based cleanup in C, route every exit through a cleanup label that calls reaper_db_transaction_destroy(&tx, &error) while tx != NULL. The future Reaper binding should map this to deterministic Drop/defer lowering.

## Build and test

SQLite support is optional at configure time. Reaper's core build does not fail on systems without SQLite development headers; the database target and its test are omitted on those systems.

    cmake -S . -B build \
      -DREAPER_ENABLE_SQLITE=ON \
      -DREAPER_BUILD_TESTS=ON \
      -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

When CMake finds SQLite3, it builds the reaper_std_database static library and the native-database test. The test covers in-memory database lifecycle, SQL parameter binding, injection-shaped text, BLOB/float/NULL round trips, zero-based indexing, copied row memory, busy close behavior, managed transaction commit/rollback, invalid multi-statement SQL and structured SQLite failures. The C facade was also checked locally with strict warnings plus AddressSanitizer and UndefinedBehaviorSanitizer.

## Native linker options

    python -m reaper program.rpr --native build/program \
      --include-dir /path/to/sqlite/include \
      --library-dir /path/to/sqlite/lib \
      --link-library sqlite3

--include-dir and --library-dir can be repeated. --link-library accepts a library name, not a raw compiler flag or path. These linker options are passed as -I, -L and -l arguments to the selected GCC/Clang-compatible host compiler. Because the current build cache does not fingerprint external headers and libraries, builds using external linker inputs bypass the content-addressed executable cache rather than risk returning a stale binary.

These options only control host linking. They do not add Reaper-level FFI declarations or permit SQLite calls from the currently supported .rpr native subset.

## Remaining language/compiler work

A future source-level std.database implementation still requires:

1. a canonical FFI declaration/import contract and C ABI lowering for integer widths, pointers, UTF-8 buffers and opaque types;
2. statically representable Result<T, E> / Option<T> with native layout and control-flow lowering;
3. ownership checking for Connection, Stmt, Transaction and row buffers, including early returns and error edges;
4. deterministic cleanup lowering for all exits, plus tests for double-close and use-after-move rejection;
5. a module-aware native AOT pipeline that links a Reaper application against reaper_std_database;
6. a complete Ynifed migration and a standalone-binary smoke test.

The current Ivan-VHS/Ynifed repository contains only its starter README and license; it does not yet contain the storage/sqlite_backend or cli/export modules from the proposal. Those migrations are therefore not claimed by this change.
