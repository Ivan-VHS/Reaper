# Reaper Resource Handles, File I/O and SQLite Runtime v1

**Contract:** `reaper.resource-runtime.v1` and `reaper.resource-ir.v2`  
**Owner:** Reaper compiler and C17 runtime  
**Status:** architecture contract; implementation maturity is tracked per vertical slice below  
**Compatibility:** additive successor to existing HIR/MIR/Typed IR; `reaper.ir.v1`, Typed IR v1, Python reference runtime and existing FFI/System Runtime ABI v1 are not silently redefined.

## 1. Architectural decision

Reaper's application-runtime extension is a compiler/runtime feature, not a thin wrapper around libc. Its semantic unit is an owned, typed resource with a checked lifetime and declared effects.

The new path is:

```text
Reaper source
  -> AST / Typed AST
  -> HIR: generic resource types, Path, ownership, borrows, effects
  -> MIR: resource operations, memory tokens, cleanup scopes and exits
  -> resource-aware typed IR v2 verification
  -> C17 backend
  -> Reaper resource runtime ABI
  -> POSIX / Win32 host adapters
  -> static SQLite amalgamation
```

The current C17 HIR/MIR implementation remains the existing scalar/control-flow implementation until the corresponding implementation gate passes. The Python reference runtime is not a fallback for native resource programs. An unsupported native construct must produce a diagnostic rather than execute in a different runtime.

The existing `reaper.ir.v1` array format remains frozen. New ownership, effects, resource metadata and cleanup semantics belong to `reaper.resource-ir.v2` and the Typed IR successor; v1 producers and consumers continue to operate unchanged.

## 2. Type model and ownership

### 2.0 Integration with existing Reaper foundations

This design is an implementation profile of the existing `RPR-BE-002 memory.lifetime` foundation, not a second ownership system. Generic handles, file/database owners, mapped regions and async borrow leases must all be checked by the same Semantic Core ownership/lifetime analysis. The `runtime_resource_total` and `valid_execution_resource_lifetimes` framework modules remain planning/metadata validators; neither is a runtime handle registry or proof of safe native ownership.

The source type layer reuses the existing generic type-application model (`type_generic`, `generic_type_application`, generic substitution and associated constraints). `Handle<T>` and `DbStmt<P,R>` are new standard nominal constructors with explicit ownership metadata. Existing `Stream<T>`, `Region<T>`, `Result<T,E>` constructors remain compatible; the resource-aware forms refine their lifetime/effect information instead of introducing duplicate generic syntax.

The current `selfhost/type_system.rpr` effect vocabulary includes the coarse `filesystem` effect. Resource IR v2 introduces finer effect identifiers such as `filesystem.read`, `filesystem.write` and `database.transaction` as subeffects. During migration, a fine filesystem effect conservatively satisfies/normalizes to the legacy `filesystem` authority; existing source and host capability IDs are not silently renumbered. The effect registry and implication rules must be upgraded as one versioned Semantic Core change before source-level resource effects are accepted.

The host trust boundary continues to use the existing capability-gated System Runtime/adapter model. Resource handles do not grant OS authority: host capabilities authorize the operation, the resource registry validates lifetime/type/rights, and the OS adapter validates its own rooted path/handle boundary. These checks are complementary and all are required.


### 2.1 Resource and boundary types

The language-level nominal types are:

| Type | Meaning | Ownership |
|---|---|---|
| `Handle<T>` | Opaque checked runtime handle to one resource of nominal type `T` | Linear by default |
| `File` | Open file resource | Linear |
| `DbConn` | SQLite database connection | Linear |
| `DbStmt<P, R>` | Prepared query with parameter contract `P` and row contract `R` | Linear |
| `MemoryRegion<'r>` | Mapped bytes borrowing the file/mapping owner for region `'r` | Linear; lifetime-bound |
| `Path` | Validated path value; not an arbitrary string | Copyable immutable value |
| `Stream<T>` | Bounded single-pass block stream | Linear unless an explicit replayable source is declared |
| `IoFuture<T>` | Awaitable I/O operation retaining its resource borrow until completion/cancellation is drained | Linear |
| `Result<T, PactError>` | Explicit success/error value | Value semantics; payload follows its own ownership |

`Handle<T>` is a generic nominal type, not a synonym for `void*`, `uintptr_t` or a C pointer. The generic argument is part of type identity. `Handle<File>` cannot be passed where `Handle<DbConn>` is required even when both use the same physical pointer width.

The HIR type descriptor must preserve:

- type constructor and all generic argument IDs;
- nominal resource tag for handles;
- ownership class: `linear`, `borrowed`, or explicitly declared `shared`;
- mutability and borrow mode: shared or exclusive;
- lifetime/region identity for borrows and mapped regions;
- effect set and source span.

A raw pointer is an unsafe backend representation only. It is not a language-level resource type and is not a legal result of safe HIR lowering.

### 2.2 Linear resources and deterministic cleanup

`File`, `DbConn`, `DbStmt`, `MemoryRegion` and pending `IoFuture` values are non-copyable and non-duplicable. Ownership transfer is a move. A borrow is not an owner and cannot outlive its owner.

The source-level scope form is:

```reaper
using file := file_open_read_blocking(path)?
using db := db_open_blocking(database_path)?

// The compiler emits reverse-order cleanup on every exit.
```

An explicit `defer close(file)` is also allowed, with LIFO execution. `using` is syntax sugar for a linear binding plus an unconditional MIR cleanup action. A resource cannot be silently discarded, returned from a scope without an ownership transfer, copied into a list/map, captured by an escaping closure, or retained in an untracked global.

The compiler must reject:

- double release and use after move;
- use after release, stale generation, or wrong resource tag;
- closing a resource while an exclusive/shared borrow or pending I/O operation is live;
- a borrow escaping its owner region;
- an exit edge that bypasses required cleanup;
- a transaction escape with an active transaction;
- copying a linear resource through assignment, argument passing or aggregate construction.

No tracing GC or finalizer is involved. Runtime shutdown may perform emergency best-effort cleanup after a fatal process failure, but that is not a language lifetime mechanism and is not used to make invalid programs valid.

### 2.3 Handle ABI

The initial C17 ABI layout is:

```c
typedef struct {
    uint64_t generation;
    uintptr_t ptr;
    uint32_t type_tag;
    uint32_t flags;
} reaper_handle_t;
```

The field meanings are:

- `generation`: non-zero monotonic generation assigned by the resource registry; zero is always invalid. Generation exhaustion fails closed and never wraps.
- `ptr`: opaque runtime payload, such as `FILE *`, `sqlite3 *`, an OS file handle adapter object, or a mapping descriptor. Generated user code must never dereference it or serialize it.
- `type_tag`: stable nominal tag (`IO_FILE`, `DB_CONN`, `DB_STMT`, `MEMORY_REGION`, `IO_FUTURE`).
- `flags`: cached state/rights for diagnostics and ABI inspection; the registry's canonical state is authoritative.

A generation field in the copied value alone is not a use-after-free defense. Every operation must validate the tuple against a runtime-owned registry before accessing `ptr`. The registry owns the canonical generation, type tag, state, rights, borrow count and pending-operation count. Release invalidates the registry entry before the payload is destroyed. Reuse of the same address receives a different generation. The handle's cached flags never grant authority.

The runtime checks generation, tag, state and required rights atomically with respect to release. A successful check produces only a private, short-lived backend borrow; it does not expose a dereferenceable pointer to Reaper code. Host dispatch revalidates at its boundary as defense in depth.

The C17 contract header is `include/reaper/resource_runtime.h`. It defines ABI records and stable numeric enums only; declarations do not claim that the corresponding runtime functions are already implemented.

## 3. HIR/MIR and resource-aware IR v2

### 3.1 HIR types

HIR v2 must represent `Handle<File>`, `Handle<DbConn>`, `Handle<DbStmt<P,R>>`, `Path`, `Stream<T>`, `IoFuture<T>`, `Result<T,E>` and `MemoryRegion<'r>` as distinct type constructors. Type checking resolves generic arguments before MIR lowering. Resource ownership and effect errors are source diagnostics, not deferred C compiler errors.

Effect names are stable identifiers, not free-form strings:

- `filesystem.read`, `filesystem.write`, `filesystem.metadata`, `filesystem.map`;
- `database.read`, `database.write`, `database.schema`, `database.transaction`;
- `resource.acquire`, `resource.release`, `resource.borrow`;
- `blocking.io`, `async.io`, `memory.map`.

Function signatures expose blocking behavior: use names such as `read_blocking` and `write_blocking`, and effect annotations. Async APIs return `IoFuture<Result<T, PactError>>` and retain the borrowed handle until the future is completed or cancelled and drained.

### 3.2 Required MIR operations

The resource IR v2 opcode catalog is:

| Opcode | Result / behavior | Required verifier checks |
|---|---|---|
| `HANDLE_ACQUIRE` | Create a registry-owned handle from a validated host resource | Valid tag, initial rights/state, unique generation, owner scope |
| `HANDLE_CHECK` | Validate generation, type tag, state and required rights | Dominates every use; no raw pointer access before check |
| `HANDLE_RELEASE` | Invalidate generation, then release the payload | Live owner, no outstanding borrows/pending I/O, exactly once |
| `PATH_VALIDATE` | Convert source text/path bytes into `Path` | Encoding, NUL, traversal, root and length policy |
| `STREAM_READ_BLOCKING` | Read one bounded block | `filesystem.read`, blocking effect, checked File borrow |
| `STREAM_WRITE_BLOCKING` | Write one bounded block | `filesystem.write`, blocking effect, checked File borrow |
| `STREAM_READ_ASYNC` | Start an awaitable block read | Future owns a borrow lease until completion/drain |
| `STREAM_WRITE_ASYNC` | Start an awaitable block write | Future owns a borrow lease until completion/drain |
| `MAP_REGION` | Map a bounded file region to `Handle<MemoryRegion>` | Offset/length overflow checks, map rights, owner lifetime |
| `DB_PREPARE` | Prepare a statically checked query on a connection | Query ID/schema contract, `database.read` or `database.write` |
| `DB_BIND` | Bind a typed parameter slot | Exact parameter type/index, statement generation |
| `DB_STEP` | Advance one row or complete the statement | Row schema and result type, statement state |
| `DB_FINALIZE` | Finalize one statement | No active row borrow; exactly once |
| `TX_BEGIN` | Begin transaction/savepoint and register cleanup | Exclusive connection borrow, nesting depth |
| `TX_COMMIT` | Commit normal scope exit | Active transaction, successful statement state |
| `TX_ROLLBACK` | Roll back abnormal exit | Active transaction; cleanup cannot be skipped |

Each instruction carries source span, result type, operand IDs, resource tag where applicable, explicit effect set, cleanup scope ID and memory/effect-token input/output. Resource instructions are ordered through effect tokens; a compiler may not infer purity from the absence of a value result.

`HANDLE_CHECK` must dominate every resource access in the CFG. The verifier rejects a resource operation if the checked handle identity/generation does not match the operand, if the check is in another incompatible control-flow path, or if release can reach the operation without a new acquire. The C17 backend still calls the validating runtime entry point for each resource operation; optimizer passes may not delete a check based solely on pointer equality.

### 3.3 Cleanup CFG

MIR v2 owns explicit cleanup scopes. A cleanup scope records resources and transaction actions in acquisition order; cleanup executes in reverse order. Every `return`, propagated `Err`, explicit `throw`, loop exit, cancellation and function-unwind edge is rewritten through the appropriate cleanup ladder.

Cleanup semantics:

- normal `using` exit: release the owner;
- early return/error/panic/cancel: release all active owners in reverse order;
- transaction normal lexical completion: attempt COMMIT;
- any abnormal transaction exit: ROLLBACK;
- COMMIT failure: attempt ROLLBACK and return the commit error, preserving a secondary rollback failure as diagnostic context;
- cleanup itself never silently replaces the original application error.

Cleanup blocks are ordinary verified CFG blocks with explicit terminators and resource effects. A transaction is not represented as an ordinary callback or an implicit C destructor.

## 4. File I/O and Path

### 4.1 Path is not String

`Path` is constructed only by a checked constructor or trusted path join. It is not implicitly convertible from `String`. The constructor returns `Result<Path, PactError>` and runs before any system call.

The default hosted path policy rejects:

- empty paths, embedded NUL and malformed encoding;
- any `..` component and ambiguous dot/empty components after normalization;
- absolute paths, drive prefixes and UNC paths unless the caller explicitly has an absolute-path capability;
- paths that escape the configured root after normalization;
- Windows paths exceeding the configured UTF-16 code-unit policy (conservative default: 260 units);
- components exceeding the target filesystem limits and paths exceeding the configured UTF-8 byte budget.

The 260-unit Windows limit is a Reaper policy default, not a claim that Windows itself universally rejects longer paths. Long-path support requires an explicit target capability and manifest policy. POSIX limits are checked against the target's path/component limits rather than reusing the Windows constant.

Lexical validation alone does not prevent symlink/reparse-point escapes. Rooted opens must resolve relative to a trusted directory handle and use platform facilities that prevent escaping the root; where the host cannot guarantee this, the adapter must refuse the hardened operation rather than claim sandbox safety.

A validation failure returns a typed `PactError`. It must not abort the process, crash the compiler or pass an unchecked string to the OS.

### 4.2 Unified block stream

A file is a byte/block stream and can feed the existing `[::]` pipeline. The stream contract uses bounded caller-owned blocks rather than unbounded reads or intermediate whole-file allocations. The proposed `->*` operator means repeated block consumption: the sink receives each block in order until EOF, cancellation or the first error.

Illustrative v2 syntax (not accepted by the current parser until its grammar gate passes):

```reaper
using file := file_open_read_blocking(path)?
file [::] read_blocks_blocking(4096) ->* decode_pcm16
```

The same block envelope can carry bytes, PCM16 frames or a typed domain block. It includes length, sequence/offset, format tag and bounded storage. Block size, alignment and byte-order conversion are explicit. A short read is a valid partial block; EOF is a value, not a zero-filled fabricated block.

The language-facing API does not call `fread`/`fwrite` directly. POSIX adapters use checked `openat/read/write/pread/pwrite`-style operations; Win32 adapters use `CreateFileW/ReadFile/WriteFile`. If a hosted compatibility adapter uses stdio internally, it remains behind the validated block adapter and is not exposed to generated code or the language ABI.

Blocking signatures are named explicitly (`read_blocking`, `write_blocking`). Async signatures (`read_async`, `write_async`) return awaitable futures. The v1 implementation may use synchronous system calls only; the ABI reserves completion/cancellation semantics so IOCP on Windows and io_uring or an equivalent approved adapter on Linux can be added without changing source-level types.

### 4.3 Zero-copy mapping

`MAP_REGION` creates a read-only or explicitly writable `MemoryRegion<'r>` backed by `mmap/munmap` on POSIX or `CreateFileMapping/MapViewOfFile/UnmapViewOfFile` on Windows. Offset alignment, length, overflow, permissions and address-space limits are checked before mapping. The mapped region borrows the source File owner; it cannot outlive it, and the file cannot be released while the region is live. Mutation requires an explicit writable mapping capability and flush policy. The safe default is read-only.

## 5. SQLite: static runtime and compile-time query contracts

### 5.1 Static linkage

SQLite is the embedded database engine, not an optional runtime plugin. Beta adds the upstream SQLite amalgamation (`sqlite3.c` and `sqlite3.h`) as a separately compiled static C17 target. The exact upstream release, source URL, SHA-256, license text and compile flags are pinned in a dependency lock/manifest. The runtime must not use `dlopen`, `LoadLibrary`, extension loading or an arbitrary system SQLite shared library.

The initial hardening profile disables loadable extensions and URI-based implicit file selection, enables foreign keys, selects a deterministic threading policy, and fixes locale/collation/time behavior at the Reaper layer. No application is allowed to silently load extensions from the filesystem. SQLite's own license and upstream attribution ship with the build.

The CMake target is planned as `reaper_sqlite_amalgamation` (`STATIC`) compiled from the pinned `vendor/sqlite/sqlite3.c`; it is linked into the Reaper runtime archive/executable. The amalgamation is not present in this architecture-only increment and no SQLite functionality is claimed implemented by it.

### 5.2 Schema-as-type and SQL subset

A compile-time schema declaration is the authority for query typing. A query cannot infer a trustworthy row type from a database that may be absent or changed at runtime. The compiler parses a deliberately bounded SQL subset (initially SELECT and INSERT; later UPDATE/DELETE), resolves table/column names and types against the declared schema/migration version, and emits a stable query descriptor.

For each accepted query the compiler generates:

- a nominal parameter record and a specific typed bind wrapper;
- a row/result C17 struct with statically checked field types and nullability;
- a stable query ID, schema version, canonical SQL text and expected column layout;
- a runtime prepare/check path using `sqlite3_prepare_v3` against the actual connection;
- a typed step/row decode wrapper and statement cleanup path.

For example, `bind_user_query(id: i64, name: Str)` is generated from the SQL parameter layout. User source never calls untyped `sqlite3_bind_*` functions. A wrong parameter type, index, nullable contract or selected column is a compile-time error when the declared schema is known.

SQLite still prepares statements at runtime because a `sqlite3_stmt*` belongs to a live connection and the actual database schema can drift. The generated wrapper validates schema version and result metadata at prepare time. A drifted database returns `SchemaMismatch`; the compiler must not pretend it validated a database it did not inspect.

The initial SQL grammar rejects unknown functions, dynamic table/column identifiers, untyped `SELECT *`, nondeterministic functions in deterministic query contexts, unbounded multi-statements, and implicit schema mutation. Query text is a compile-time constant; parameters are bound values only.

### 5.3 Transactions and optimizer ordering

`transaction(db) { ... }` creates a transaction scope. Top-level scope uses BEGIN/COMMIT/ROLLBACK; nested scopes use SAVEPOINT/RELEASE/ROLLBACK TO. The DB connection is exclusively borrowed for the scope. The cleanup CFG guarantees COMMIT on normal lexical completion and ROLLBACK on every abnormal exit, including propagated `Err`, early return, panic and cancellation.

Database instructions carry read/write/schema/transaction effects. `DB_BIND` and statement stepping are ordered within a statement. Writes are barriers: no optimizer pass may reorder, merge, remove or move a write across an observable effect, transaction boundary or other write. Independent pure reads may be reordered only if they share the same connection snapshot and have no volatile SQL functions, triggers with observable side effects, virtual tables or other external effects. The initial safe profile preserves source order for all DB operations.

## 6. Error model and deterministic behavior

The language reports `Result<T, PactError>`; system code maps platform-specific errors into a stable `reaper_sys_error_t` taxonomy. The stable code is the program-visible identity; POSIX `errno`, Win32 `GetLastError()` and SQLite result integers are retained only as diagnostic native causes and are never exposed as magic numbers in user source.

At minimum the taxonomy distinguishes invalid path, path escape, path too long, not found, permission denied, resource closed, stale generation, wrong resource type, borrow conflict, I/O failure, EOF, busy/locked, constraint, schema mismatch, database corruption, disk full, read-only, cancellation, unsupported operation, overflow and out-of-memory.

Error mapping must be table-driven and tested on every supported host. It may not classify every native error as generic I/O if that loses a stable category. Same operation, same persisted filesystem/database state, same target policy and same input produce the same Reaper error code and deterministic result ordering. Native diagnostic text is not a stable program contract.

## 7. Native toolchain and bootstrap

- Runtime and codegen remain freestanding-compatible C17 modules at the language boundary; new runtime syntax is not required to compile the runtime itself.
- The first implementation must build using the current bootstrap compiler or a clean host C17 compiler without depending on new `using`, generic-resource or SQL-macro syntax.
- SQLite is a static archive/object input. The release must not acquire a runtime dependency on `sqlite3.dll`, `libsqlite3.so` or another third-party SQLite library.
- CRT linkage is selected explicitly per target profile: static CRT for the Windows release profiles where the toolchain supports it; no arbitrary third-party runtime DLLs. The approved dynamic dependency set contains only documented platform system APIs needed by the selected adapter.
- All resource and database errors return through the same result/error ABI. No new API may abort the process for an invalid Path, stale handle or SQLite constraint.
- A build that lacks the selected host adapter must fail configuration or return `AdapterUnavailable`; it must not silently use dynamic library probing.

## 8. Vertical-slice gates

### Alpha — Resource Handle + synchronous File I/O

Deliver: resource handle ABI and registry, generation/type/rights checks, linear ownership diagnostics, `Path` validation, bounded block reads/writes, normalized system errors, `using/defer` cleanup lowering, and C17 host adapters.

Acceptance: read a configuration file and write a log through the block API; reject traversal and invalid paths with `PactResult::Err`; stale/released handles fail deterministically; every early return releases the file; test the same contract on Windows and POSIX. No SQLite dependency is required for Alpha.

### Beta — Static SQLite + compile-time typed queries

Deliver: pinned static amalgamation, schema declaration and versioning, SELECT/INSERT parser, typed query descriptors, generated bind/result structs, statement prepare/step/finalize wrappers, schema drift checks and DB effect ordering.

Acceptance: typed CRUD with SELECT/INSERT, compile-time rejection of an invalid column/type/bind count, static linkage evidence proving no SQLite shared-library dependency, deterministic result/error fixtures. Transactions are not yet part of the Beta acceptance claim.

### Gamma — Transactions + mmap + atomic import

Deliver: cleanup-scope transaction lowering, savepoint nesting, commit/rollback error mapping, MAP_REGION on POSIX/Windows, and bounded import pipeline.

Acceptance: WAV metadata and PCM16 blocks are imported into SQLite inside one transaction; simulated failure at each import stage leaves no partial committed rows; mapping is unmapped on every exit; full-bundle and checksum/error fixtures are repeatable.

## 8.1 Implemented Alpha registry increment

The native C17 resource registry is now an executable, bounded runtime primitive:

- Registry creation allocates a fixed-capacity slot table and borrow-lease table once. Registration, validation, borrow and release use those preallocated tables.
- Public handle tokens contain a 1-based opaque slot ID, never a payload address. A runtime-instance-wide 64-bit generation distinguishes reused slots and registry objects linked to the same runtime instance; generation exhaustion fails closed. Handles must not be transferred between separately linked copies of the runtime.
- Every access validates registry membership, generation, nominal resource tag and required rights. Cached handle flags are advisory only.
- Shared borrows may coexist. An exclusive borrow conflicts with every other borrow. Every lease has a unique single-use ID, so copied or repeated lease-end calls are rejected.
- Release is exactly-once, rejects live borrows, marks the slot closing before invoking the host destructor outside the registry lock, and only then makes the slot reusable.
- Registry operations are synchronized. Registry destruction requires external synchronization against concurrent API calls and succeeds only when no resources or leases remain.

The public API is declared in \`include/reaper/resource_runtime.h\`, implemented in \`src/resource_runtime.c\`, linked into \`reaper_core\` through CMake, and covered by \`native-resource-runtime-registry-v1\` CTest. The native test covers type/rights rejection, stale generations after slot reuse, registry isolation, shared/exclusive conflicts, copied lease rejection, release while borrowed, bounded capacity and exactly-once destruction.

**Still not implemented by this increment:** rooted \`Path\` resolution, POSIX/Win32 file adapters, synchronous block I/O, resource-aware HIR/MIR/IR v2 lowering, compiler-emitted runtime calls, compile-time linear ownership, \`using/defer\` cleanup insertion, SQLite, mmap and async I/O. The registry is a runtime foundation, not evidence that those source-language operations compile or execute.

## 9. Explicit non-goals of this architecture increment

This contract does not claim that the parser, HIR/MIR lowerer, filesystem adapter, SQLite amalgamation, SQL typechecker, async executor, mmap adapter or transaction cleanup backend has already been implemented. It establishes their versioned acceptance boundary. Application-specific config parsers, loggers and WAV importers are intentionally deferred until the Alpha/Beta/Gamma runtime gates pass.
