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


## Semantic Novelty Engine SNE-12 v1

Import the bounded semantic feature contracts with:

    import "stdlib/semantic_novelty.rpr" as sne
    make pain := sne["pain_score"](8000, 5000, 3000)
    make hypothesis := sne["concept_prediction"](9000, 1500, 8, 5, 7000)
    emit pain
    emit hypothesis[3]

SNE-12 includes Workframe delegation, native-window and service lifecycle contracts, pain scoring, typed zero, evidence-adjusted concept prediction, predicates, stable duplicate removal, the Suslik result cache, explicit presentation-profile grooming, weighted taste and price-durability stress tests.

The Reaper module is reference-runtime source. The C17 library provides bounded native counterparts for the algorithms and lifecycle validators; it does not open OS windows or spawn processes. Those effects require DAK host capabilities. See docs/SEMANTIC_NOVELTY_ENGINE_V1.md.
