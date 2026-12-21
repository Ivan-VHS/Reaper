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
