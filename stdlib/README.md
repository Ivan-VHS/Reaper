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


## Game Engine Policy v1

Import bounded game-command and simulation-profile validators with:

    import "stdlib/game_engine.rpr" as game
    make valid := game["game_engine_profile_valid"](60, 4, 8, 250000000)
    emit valid

The module validates Reaper-side intent for a DAK user-space runtime. It does not implement simulation, renderer, physics, device access or OS authority. See docs/REAPER_GAME_ENGINE_POLICY_V1.md.
