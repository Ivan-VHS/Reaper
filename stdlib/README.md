# Reaper standard-library entry points

## BUA — the unified language/runtime base

New general-purpose Reaper code should import BUA once and select the domain it needs:

```reaper
import "stdlib/bua.rpr" as bua

make value := bua["language"]["language_checked_add"](120, 10, 8, false)
make quota_ok := bua["memory"]["memory_quota_valid"]([100, 8, 1024, 4096])
make queue_ok := bua["concurrency"]["concurrency_queue_admit"](3, 1, 4)

emit value
emit quota_ok
emit queue_ok
```

BUA exposes twelve domain modules, all 66 sequential foundation profiles, a canonical Result shape,
checked fixed-width arithmetic and facades over the existing package, graph, lifecycle, resource,
locale, target, effect, diagnostic and release providers. Importing BUA does not grant filesystem,
network, process, clock or device capabilities. Legacy provider modules remain available during
migration; use domain_module or legacy_domain_module to resolve older names.

See docs/BUA_UNIFIED_ARCHITECTURE_V1.md for the source map, C17 umbrella header and retirement gates.

# Reaper framework standard-library facade

The `stdlib/` directory contains explicitly imported Reaper modules. These modules do not create a second runtime, grant host privileges or hide module loading. Each module reports only its implemented source-level operations; platform and compiler features continue to require their own explicit host/compiler contracts.

## Framework suite

```reaper
import "stdlib/frameworks.rpr" as frameworks

make locale := frameworks["get_framework"]("Lokaliza")
make translated := locale["locale_plural_category"]("uk", 23)
emit translated
```

The facade re-exports the ten independent framework modules. Lifecycle and resource ownership remain in ДОМ.

## SaaS common library v1

```reaper
import "stdlib/saas_common.rpr" as saas

make candidate := saas["normalize_email"](" Alice@Example.COM ")
when result_is_ok(candidate) {
    emit result_value(candidate)
} otherwise {
    emit result_error(candidate)
}
```

`saas_common.rpr` exports fifty bounded helpers covering validation, authorization and tenancy, billing, rate limits and queues, pagination and search, feature flags and configuration, audit records, webhooks and telemetry. Its exact runtime boundary and complete API are specified in [`SAAS_COMMON_LIBRARY_V1.md`](../docs/SAAS_COMMON_LIBRARY_V1.md) and [`saas_common.v1.json`](saas_common.v1.json).

The current supported profiles are the reference tree-walk runtime and bytecode VM. The C17/native subset does not yet execute the full map/list/closure surface required by this module. It performs no ambient network, clock, filesystem or process access. In-memory state helpers do not provide distributed transactions, persistence, cryptography, payment settlement or webhook delivery.