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

## Game Engine Policy v1

Import bounded game-command and simulation-profile validators with:

    import "../../stdlib/game_engine.rpr" as game
    make valid := game["game_engine_profile_valid"](60, 4, 8, 250000000)
    emit valid

The module validates Reaper-side intent for a DAK user-space runtime. It does not implement simulation, renderer, physics, device access or OS authority. See docs/REAPER_GAME_ENGINE_POLICY_V1.md.

## Unified Sprite Forge v1

Import the one-operation request validator and existing `sprite.set` command builder with:

    import "stdlib/game_sprite_forge.rpr" as sprites
    make valid := sprites["sprite_forge_request_valid"](request)
    emit valid

The C17 image pipeline consumes decoded RGBA8 buffers and applies one reference palette across a bounded batch. File decoding, texture registration and rendering remain host-owned. See `docs/REAPER_UNIFIED_SPRITE_FORGE_V1.md`.

## Offline Fighting Policy v1

Import bounded local-fighting contracts with:

    import "stdlib/offline_fighting.rpr" as fighting
    make local_match := fighting["offline_fighting_profile_valid"](60, 2, true, false)
    make ordered_inputs := fighting["offline_fighting_input_stream_valid"](
        [[1, 10, 0, 4], [2, 11, 1, 32]], 2, 63, 0, 0, 32
    )
    emit local_match
    emit ordered_inputs

The module validates offline 1-v-1 profiles, ordered input histories, local replay records, fixed-step budgets, integer combo proration, presentation-only animation metadata and bounded stage-camera geometry. It has no host, device, filesystem, clock or network effects. Contact resolution, damage, match state and replay persistence remain owned by the native game runtime. See docs/REAPER_OFFLINE_FIGHTING_LIBRARY_V1.md.


## Visual Authority 2027

Import the deterministic, host-neutral visual-system API:

```reaper
import "reaper/stdlib/visual_authority_2027.rpr" as visual

make valid := visual["brand_2027_contract_valid"]()
make dark_tokens := visual["brand_2027_json_export"]("dark")
make dark_css := visual["brand_2027_css_export"]("dark")
emit valid
```

The module defines the supplied signal palette, separate dark/light semantic tokens, typography and CJK roles, 8 px geometry, motion and reduced-motion resolution, WCAG contrast calculations, documentation, imagery, performance, localization and governance policies. JSON and CSS generators return text; writing files, loading installed fonts, rendering graphics and auditing screenshots remain explicit host/CI responsibilities. Text is checked against the 7:1 AAA threshold. The specified tertiary `#606070` is retained but fails AAA on Void Black, so it is not approved for normal text.
