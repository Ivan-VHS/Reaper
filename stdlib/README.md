# Reaper framework standard-library facade

Import the framework suite from a Reaper program with:

\`\`\`reaper
import "stdlib/frameworks.rpr" as frameworks

make locale := frameworks["get_framework"]("Lokaliza")
make translated := locale["locale_plural_category"]("uk", 23)
emit translated
\`\`\`

The facade re-exports the ten independent framework modules. It does not create a second runtime, grant host privileges or hide module loading. Lifecycle and resource ownership remain in ДОМ. Each framework reports only its implemented source-level operations; platform and compiler features continue to require their own explicit host/compiler contracts.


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
