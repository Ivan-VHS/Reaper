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

```reaper
import "stdlib/frameworks.rpr" as frameworks

make locale := frameworks["get_framework"]("Lokaliza")
make translated := locale["locale_plural_category"]("uk", 23)
emit translated
```

The facade re-exports the ten independent framework modules. Lifecycle and resource ownership remain in ДОМ.

## SaaS common library v1

## Discourse Semantics v1

Import the seven composable speech-structure operations with:

    import "stdlib/discourse.rpr" as discourse
    make statement := discourse["create"]("memo-01", "An initial statement")
    make views := statement :: discourse["facetator"]([
        ["wording", "form", "Inspect the wording."],
        ["impact", "consequence", "Inspect the consequences."]
    ])

The module provides facetator, vetograph, amendment_walk, preambulator, jurisdictioner, sublanding and hum_regulator. Operations are pure, bounded and composable through the existing :: pipeline. The module models discourse metadata; it does not generate audio or grant host effects. See docs/DISCOURSE_SEMANTICS_V1.md for the versioned value shape, limits, diagnostics and conformance boundary.


## SaaS Common v1

make candidate := saas["normalize_email"](" Alice@Example.COM ")
when result_is_ok(candidate) {
    emit result_value(candidate)
} otherwise {
    emit result_error(candidate)
}
```

`saas_common.rpr` exports fifty bounded helpers covering validation, authorization and tenancy, billing, rate limits and queues, pagination and search, feature flags and configuration, audit records, webhooks and telemetry. Its exact runtime boundary and complete API are specified in [`SAAS_COMMON_LIBRARY_V1.md`](../docs/SAAS_COMMON_LIBRARY_V1.md) and [`saas_common.v1.json`](saas_common.v1.json).

The module provides validation, RBAC/tenant policy, billing arithmetic, quota calculations,
in-memory queue helpers, pagination, feature flags, audit data shapes and webhook envelopes.
It is not a network, storage, authentication or payment provider. See
`docs/SAAS_COMMON_V1.md` for capability boundaries and conformance tests.


## Game Engine Policy v1

Import bounded game-command and simulation-profile validators with:

    import "stdlib/game_engine.rpr" as game
    make valid := game["game_engine_profile_valid"](60, 4, 8, 250000000)
    emit valid

The module validates Reaper-side intent for a DAK user-space runtime. It does not implement simulation, renderer, physics, device access or OS authority. See docs/REAPER_GAME_ENGINE_POLICY_V1.md.

## Quantum Semantic Runtime v1

Import the modular reasoning and runtime-contract facade with:

    import "stdlib/quantum_semantic_runtime.rpr" as qsr
    emit qsr["qsr_module_catalog"]()

The facade groups deterministic hypothesis-space reasoning, semantic/syntax projections,
allocation observations, logical lifecycle generations, isolation and stream ledgers, and
function/parameter directives. These are source-level contracts over the current reference
runtime; consult `docs/QUANTUM_SEMANTIC_RUNTIME_V1.md` for the exact implementation and
host/compiler qualification boundaries.
