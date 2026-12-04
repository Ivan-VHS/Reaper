# Reaper Framework Federation v2 — six final families

**Schema:** `reaper.framework-registry/v2`  
**C ABI:** `reaper.framework-cabi.v2`  
**Canonical public families:** exactly six  
**Legacy operation contracts:** 120 retained and grouped under five families  
**Maturity:** native C17 registry, lookup, bounded callback bridge and signature validation implemented; native domain handlers remain contract-only

## Canonical family registry

| Public family | Stable ID | Domain | Retained legacy operation bundles |
|---|---|---|---:|
| Kapsul | `kapsul` | Application composition, packages, language features, collections and resource primitives | 36 |
| ESTROMO | `estromo` | Async jobs, events, channels and reactive workflow coordination | 24 |
| PZERO | `pzero` | Invariants, capability policy, quality gates, fault recovery and privacy-aware metrics | 36 |
| Odin-Odin | `odin-odin` | Neural model/provider contracts and inference policy | 0 native C17 handlers |
| HWGX | `hwgx` | Cross-language composition, ABI and binary layouts | 12 |
| Zozo | `zozo` | Source maps, diagnostics, result/error handling and application experience | 12 |

The C17 public registry exposes only these six records. Their metadata is also represented by the Reaper-native Jora catalogue in `frameworks/jora_final_six.rpr` and the language-neutral record `frameworks/jora-final-six.v1.json`.

## Operation contract preservation

The twenty former C17 namespaces are implementation-origin labels, not public framework choices. Their 120 stable operation keys remain unchanged:

- Kapsul: former bundles 001, 004, 005, 008, 015 and 016.
- ESTROMO: former bundles 006, 012, 014 and 018.
- PZERO: former bundles 003, 009, 011, 017, 019 and 020.
- HWGX: former bundles 002 and 007.
- Zozo: former bundles 010 and 013.
- Odin-Odin: no former C17 operation bundle is reassigned. Neural Systems and Neural Contract remain explicit Reaper/reference-runtime and Python integration boundaries; C17 native neural handlers are not claimed.

Operation keys keep their original `RPR-FWK-NNN-FNN` identity. Lookups accept both the six canonical IDs/names and legacy IDs/names; a legacy lookup resolves to its new owning family. `reaper_framework_function_find()` accepts both operation names and the original stable operation key. This preserves source-level callers during migration while ensuring enumeration and public statistics show exactly six families.

## ABI v2

`include/reaper/framework_suite.h` defines:

- `REAPER_FRAMEWORK_ABI_VERSION = 2`
- `REAPER_FRAMEWORK_COUNT = 6`
- `REAPER_FRAMEWORK_LEGACY_MODULE_COUNT = 20`
- `REAPER_FRAMEWORK_TOTAL_FUNCTION_CONTRACTS = 120`

The C struct layouts and host callback boundary remain unchanged in this increment. The semantic ABI version changes because the public registry cardinality and grouping changed. Consumers that assume the former twenty-entry ordering or six operations per entry must rebuild and use the v2 count/descriptor APIs.

`reaper_framework_find("joint-baby")` is a compatibility lookup that returns HWGX. It does not create a seventh public registry entry. The same rule applies to the other old IDs listed in `legacy_framework_alias()`.

## Native API and safety boundary

The registry still exposes:

- `reaper_framework_abi_version()`
- `reaper_framework_count()`, `reaper_framework_at()`, `reaper_framework_find()`
- `reaper_framework_function_find()`, `reaper_framework_validate_arity()`
- `reaper_framework_registry_stats()`
- `reaper_framework_invoke()`

The callback dispatcher validates family/operation lookup, arity and the 1 MiB request/response bounds. It calls only a host-owned callback supplied by the caller. It does not load modules, grant capabilities or run domain operations.

**Verified registry scope:** 6 public families, 120 operation contracts, 8 registry API functions, 0 executable native C17 domain handlers and 0 Reaper source-to-C ABI bindings. The zeroes are intentional maturity declarations, not missing counters.

## Verification

The native C test suite checks:

- exact six-family enumeration and per-family contract counts (36, 24, 36, 0, 12, 12);
- preservation of all 120 operation contracts and stable operation keys;
- canonical and legacy lookup aliases;
- operation arity checks by operation name and stable key;
- v2 ABI metadata and public statistics;
- explicit bounded host dispatch, callback error normalization and oversized payload rejection.

The previous [Framework Federation v1](REAPER_FRAMEWORK_FEDERATION_V1.md) is retained as a historical record of the original twenty-namespace registry. It is not the current public registry specification.
