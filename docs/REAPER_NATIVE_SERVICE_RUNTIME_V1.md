# Reaper Native Service Runtime v1

**Contract:** `reaper.native-host-gateway/v1`  
**Owner:** Reaper language platform  
**Source implementation:** `.rpr`  
**Status:** Reaper policy modules and a C17 Reaper-to-platform dispatcher are present; platform-specific system and vendor-library callbacks are still incomplete.

This increment moves application decisions and service policy into Reaper source. It does not pretend that an `.rpr` request envelope performs a system call. The OS and vendor-library mechanisms remain behind a narrow, versioned host ABI until Reaper has a verified dispatcher.

## 1. Ownership boundary

Reaper owns:

- operation identity, argument shape, ordering and deterministic policy;
- effect declarations, grants, allowlists, denials and timeout budgets;
- rooted Path construction and file-block semantics;
- database schemas, canonical typed query construction, parameter validation and transaction state;
- network destination allowlists, HTTPS-only policy, response-size limits and redirect decisions;
- release selection, host/architecture compatibility, archive path admission, installation staging and publication intent;
- bootstrap evidence policy and deterministic test manifests/reports.

The native host adapter owns only mechanisms that require the operating system or a vendor engine:

- opening a trusted root handle, POSIX `openat`/Win32 rooted handle operations, byte transfer, flush and atomic rename;
- validating generation/type/rights for platform proxy handles in `platform_runtime.c`; the separate `resource_runtime.c` typed registry is now a built static library with lifecycle/borrow tests, but conversion from VM `Handle<T>` values into that registry is not yet wired;
- invoking the pinned static SQLite engine and translating its result codes;
- socket/TLS transport, certificate verification and bounded response streaming;
- SHA-256, archive decompression and filesystem publication primitives;
- cancellation, clock/deadline enforcement and platform error translation.

The adapter must not choose a product, select a release, construct SQL, broaden a path root, retry a redirect to a new host, decide whether an effect is allowed, execute package scripts or bypass a Reaper decision. It receives an already validated operation request and must revalidate the grant and resource handle at the point of use.

## 2. Host gateway

Sources: `stdlib/runtime/host_gateway.rpr`, `include/reaper/host_gateway.h`, `src/reaper_host_gateway.c`

The gateway defines an allowlisted operation catalogue and validates a request against the current authorization record. It rejects a request unless:

1. its effect set is declared, granted, allowed and not denied;
2. all operation capabilities are present in the explicit grant;
3. the required adapter is bound;
4. the runtime profile admits the operation;
5. the timeout is within both the operation and grant budgets;
6. the request identifier, ABI version and payload envelope are valid.

The request envelope is:

```text
HOST_REQUEST_V1
  abi_version
  request_id
  operation
  adapter_id
  runtime_profile
  effects[]
  capabilities[]
  timeout_ms
  payload
  grant_id
```

The response envelope is `HOST_RESULT_V1`. Its request ID must match the originating request. A successful result cannot also carry an error code; an error result must carry a stable Reaper error identifier. The C dispatcher maps the closed Reaper operation names to typed `ReaperPlatformOperation` IDs, then rechecks the exact effect set, capability set, adapter binding, runtime profile and timeout before calling `reaper_platform_call`. The platform runtime validates the current handle generation/type and checks that the rights attached to the opened handle contain the rights required by the current operation. A process-wide write grant can therefore not turn a read-only file handle into a writable handle.

Filesystem operations additionally require the `filesystem.rooted` capability. A textual root identifier is not a filesystem sandbox by itself: the adapter must bind it to a trusted directory handle and prevent symlink/reparse-point escape.

## 3. Filesystem service

Source: `stdlib/runtime/filesystem.rpr`

The public `REAPER_PATH_V1` value is a root identifier plus a relative path. Construction rejects absolute paths, drive/UNC forms, parent and dot components, repeated separators, colon, control characters and excessive path length.

File APIs create explicit host requests for:

- opening a file for read;
- opening an atomic-write staging file;
- reading or writing a bounded block;
- reading metadata;
- closing a resource.

A block is either UTF-8 text or a byte list. Binary blocks preserve values 0–255; empty EOF blocks do not fabricate data. The Reaper layer checks offsets, lengths, integer overflow and progress. It does not treat the copied `flags` field in `reaper_handle_t` as a permission grant. The native resource registry remains authoritative for generation, type, rights and borrow state.

**Not yet implemented:** the VM builtin bridge that serializes a Reaper request into `ReaperHostGatewayRequestV1`; actual POSIX `openat`/Win32 rooted file callbacks; connecting VM `Handle<T>` ownership to `reaper_resource_registry_t`; atomic-write finalization; fsync/FlushFileBuffers policy; and a real Linux/Windows backend conformance matrix. The C dispatcher reaches the injectable platform runtime callback, not an OS implementation shipped by this PR.

## 4. SQLite service

Source: `stdlib/runtime/sqlite.rpr`

The Reaper layer validates a declared schema before building a query descriptor. Identifiers must be bounded ASCII identifiers and must resolve to declared tables and columns. The v1 query builders generate canonical SQL from schema-checked identifiers:

- SELECT projection from one declared table, with no arbitrary predicates in this slice;
- INSERT into declared columns with typed positional parameters.

The validator compares the supplied SQL byte-for-byte with the canonical form, checks result-column types/nullability, bind count and parameter types, and rejects arbitrary SQL text. Integer binds are bounded to signed i64; byte binds validate every octet. The transaction state contract blocks commit while statement resources remain live and requires statements to be accounted for before normal completion.

**Not yet implemented:** a pinned SQLite amalgamation, a production static SQLite adapter, actual `sqlite3_prepare_v3`/`sqlite3_bind_*`/`sqlite3_step`/`sqlite3_finalize` calls, schema-version verification against a live database, cleanup lowering for every compiler exit edge, SAVEPOINT nesting and rollback integration. The new C dispatcher routes typed database operations to the platform callback and uses distinct `DB_CONN`/`DB_STMT` handles; the callback is still a platform integration point, not a SQLite engine.

## 5. HTTPS service

Source: `stdlib/runtime/network.rpr`

Only exact allowlisted HTTPS endpoints on port 443 are admitted. The request profile supports GET/POST with bounded request and response sizes and a bounded timeout. It does not permit automatic redirect following: each redirect must be revalidated as a new endpoint under a new grant. A response without successful TLS peer verification is rejected.

**Not yet implemented:** the socket/TLS transport adapter, certificate-chain and hostname verification, streaming body implementation, cancellation and real redirect handling. Reaper makes the routing decision; the adapter must not silently follow redirects or widen the host allowlist.

## 6. IVHS Installer service

Source: `stdlib/runtime/installer.rpr`

Reaper validates the product catalogue and Ivan-VHS repository identity, filters assets by archive type/size/HTTPS host, matches host OS and architecture, excludes draft releases, and selects the newest compatible release by publication date. Within the selected release, an exact architecture asset is preferred to a universal asset. The policy also validates publisher digests, archive member paths/types/expanded-byte and entry-count budgets, and the package manifest's product/repository/version/platform/entrypoint identity.

Installation is a staged plan: release lookup, download, digest verification, safe extraction and atomic publication. The plan explicitly says package scripts are not executed.

**Not yet implemented:** GitHub Release JSON transport/parsing, digest retrieval and SHA-256 execution, ZIP/tar decompression, archive symlink/special-file enforcement on the real filesystem, manifest loading, staged tree audit and atomic installation. Until these are wired and tested, this is the Reaper policy/planning implementation, not a usable installer binary.

## 7. Bootstrap and test tooling

Sources:

- `selfhost/bootstrap_driver.rpr`
- `selfhost/test_runner.rpr`

The bootstrap driver calls the existing Reaper-authored execution kernel for compile, VM execution and native-plan generation. It evaluates rebuild evidence only when seed/source/output hashes, self-compile, deterministic rebuild, conformance and foreign-toolchain inventory are present. It distinguishes `REBUILD_AGREEMENT` from a release or self-contained claim.

The test runner accepts only a bounded static manifest of repository-relative `.rpr` paths, records pass/fail/skip outcomes, rejects duplicate result records and refuses to finalize with missing required tests. It does not dynamically import arbitrary files from the host filesystem.

**Not yet implemented:** a standalone signed stage-0 Reaper compiler seed, a self-hosted compiler that compiles the whole Reaper source tree, a native loader/linker and a test runner that can execute without the Python reference host. The current CI invocation still uses `python -m reaper` to launch and host the Reaper modules.

## 8. Conformance

The following Reaper test programs are added:

- `selfhost/runtime_services_tests.rpr`
- `selfhost/bootstrap_driver_tests.rpr`
- `selfhost/test_runner_tests.rpr`
- `tests/test_resource_runtime_registry.c`
- `tests/test_reaper_host_gateway.c`

They are statically imported by `selfhost/reaper_test_runner.rpr` and invoked by the main CI workflow.

Run on the current reference host:

```sh
python -m reaper --check selfhost/runtime_services_tests.rpr
python -m reaper selfhost/runtime_services_tests.rpr
python -m reaper --check selfhost/bootstrap_driver_tests.rpr
python -m reaper selfhost/bootstrap_driver_tests.rpr
python -m reaper --check selfhost/test_runner_tests.rpr
python -m reaper selfhost/test_runner_tests.rpr
python -m reaper selfhost/reaper_test_runner.rpr
```

A passing run proves the Reaper source contracts exercised by the reference host. It does not prove native host dispatch, static SQLite linkage, POSIX/Win32 parity or self-hosting closure.

The native C test suite also exercises the resource registry and the C host dispatcher: read-only handles cannot be elevated by process-wide grants, SQLite connection/statement handles are generation-checked, and denied effects/adapters/profiles/time budgets do not reach the platform callback. The platform callback is mocked in these tests; no real OS file operation or SQLite engine is claimed.

## 9. Completion gates

| Slice | Required evidence before it is called implemented |
|---|---|
| Host gateway | VM builtin serialization into the C dispatcher; a production callback registry; request/result correlation and grant expiry enforcement during long operations |
| Filesystem | Root-handle confinement in real POSIX/Win32 callbacks, byte-exact read/write, stale resource-registry handles, borrow integration, atomic-write recovery on Windows and POSIX |
| SQLite | Pinned source digest/license, static-link evidence, typed CRUD, schema drift rejection, transaction rollback tests and no shared SQLite dependency |
| HTTPS | Verified TLS peer identity, host allowlist enforcement, size/deadline/cancellation tests and redirect re-admission |
| Installer | Real release download, SHA-256 verification, archive traversal/symlink/zip-bomb fuzz corpus, staging rollback and atomic publish tests |
| Bootstrap | Signed stage-0 binary, whole-tree self-compilation, reproducible second rebuild, Reaper-only test/package/release path on a clean host |
| Test runner | Executes the complete static test manifest under Tree-walk and VM, then under the qualified native runtime |

Python bootstrap and compatibility files must remain until every dependent surface has passed its gate. A filename with an `.rpr` suffix, a schema contract or a green reference-host test is not enough to retire the legacy implementation.
