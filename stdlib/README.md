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

Import the original framework suite from a Reaper program with:

```reaper
import "stdlib/frameworks.rpr" as frameworks

make locale := frameworks["get_framework"]("Lokaliza")
make translated := locale["locale_plural_category"]("uk", 23)
emit translated
```

The facade re-exports the original ten independent framework modules. It does not create a second runtime, grant host privileges or hide module loading. Lifecycle and resource ownership remain in ДОМ. Each framework reports only its implemented source-level operations; platform and compiler features continue to require their own explicit host/compiler contracts.

## Next10 — second independent family

Import the second set of ten focused policy frameworks with:

```reaper
import "stdlib/next10.rpr" as next10

make flow := next10["get_framework"]("Flow123")
make checked := flow["validate_flow"]([
    ["load", []],
    ["parse", ["load"]]
])
emit checked[0]
```

The Next10 facade is independent from `stdlib/frameworks.rpr`; it does not change the original suite's count, names or module behavior. See `frameworks/next10/README.md` for the ten domains and their capability boundaries.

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


## Game Script Sandbox Admission Policy v1

Import capability and quota admission helpers with:

    import "stdlib/game_sandbox_policy.rpr" as sandbox
    make valid := sandbox["game_script_manifest_valid"](manifest)

The module rejects capabilities outside the exact allowlist and validates bounded memory, instruction, stack, command and host-call budgets. It does not provide a sandbox executor or enforce runtime resource meters. See docs/REAPER_GAME_SCRIPT_SANDBOX_POLICY_V1.md.

## Game Engine Policy v1

Import bounded game-command and simulation-profile validators with:

    import "stdlib/game_engine.rpr" as game
    make valid := game["game_engine_profile_valid"](60, 4, 8, 250000000)
    emit valid

The module validates Reaper-side intent for a DAK user-space runtime. It does not implement simulation, renderer, physics, device access or OS authority. See docs/REAPER_GAME_ENGINE_POLICY_V1.md.

## Понбл Fighter Policy v1

Import simultaneous-action and presentation-cue validators with:

    import "stdlib/ponbl_fighter.rpr" as fighter
    make pair_ok := fighter["ponbl_fighter_pair_valid"](actions, 41, 1, 100)
    emit pair_ok

The module admits exactly two fighter actions for one match/round/tick and validates bounded
visual cue batches. Presentation ordering is deterministic but never decides combat priority.
See `docs/PONBL_FIGHTER_PROFILE_V1.md` for the contract and current implementation limits.
