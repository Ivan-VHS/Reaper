# Reaper framework standard-library facade

Import the framework suite from a Reaper program with:

\`\`\`reaper
import "stdlib/frameworks.rpr" as frameworks

make locale := frameworks["get_framework"]("Lokaliza")
make translated := locale["locale_plural_category"]("uk", 23)
emit translated
\`\`\`

The facade re-exports the ten independent framework modules. It does not create a second runtime, grant host privileges or hide module loading. Lifecycle and resource ownership remain in ДОМ. Each framework reports only its implemented source-level operations; platform and compiler features continue to require their own explicit host/compiler contracts.


## SaaS Common v1

Import reusable pure-policy helpers from an application domain with:

    import "../../stdlib/saas_common.rpr" as saas
    make normalized := saas["normalize_email"]("USER@example.com")
    emit result_is_ok(normalized)

The module provides validation, RBAC/tenant policy, billing arithmetic, quota calculations,
in-memory queue helpers, pagination, feature flags, audit data shapes and webhook envelopes.
It is not a network, storage, authentication or payment provider. See
`docs/SAAS_COMMON_V1.md` for capability boundaries and conformance tests.


## SQLite Database v1

Import the local SQLite layer with canonical module names:

    import "std.database" as database
    import "std.database.ffi" as sqlite_ffi

It exposes typed SQL values, parameterized prepared statements, structured Result errors,
row decoding, explicit resource cleanup and rollback-capable transactions. Native SQLite
access is opt-in through the host's `--allow-native-ffi` setting. The adapter keeps raw
SQLite pointers inside the runtime. See `docs/STD_DATABASE_SQLITE_V1.md` and
`examples/database_sqlite.rpr` for the full contract and executable example.
