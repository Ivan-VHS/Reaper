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


## HopeYouRise Fighter Core v1

Import the deterministic fighting-game policy with:

    import "games/hope_you_rise/fighter_core.rpr" as fight
    make move_phase := fight["hy_fighter_attack_phase"](5, move)
    emit move_phase

The module validates move windows, hitbox geometry, guard rules, combo scaling, meter, input buffers and round outcomes. Presentation metadata lives in `games/hope_you_rise/presentation.rpr`; native rendering and physics remain backend responsibilities. See `docs/HOPE_YOU_RISE_FIGHTER_V1.md`.
