# Ponble Combat Policy v1

**Contract:** `reaper.ponble-combat-policy/v1`  
**Owner:** Reaper  
**Native game owner:** Ponble  
**Platform integration owner:** Duck (repository: `Ivan-VHS/DAK`)  
**Status:** Reaper reference-policy slice; tree-walk / VM CI evidence pending

## Purpose

This profile moves the stable, deterministic parts of Ponble's combat contract into executable Reaper source. It deepens Reaper through a real domain workload while preserving the current language boundary: no new keywords, operators, parser mode, IR opcode, implicit clock, filesystem access, process launch, or device effect is introduced.

The native C++20 game remains authoritative for rendering, input polling, animation, hit presentation, local match flow and the existing combat resolver. Reaper evaluates pure policy predicates and calculations; a Reaper result is data, not a capability and not permission to mutate the game.

## Reaper sources

- `stdlib/ponble_combat.rpr` — pure reusable combat-policy functions.
- `tests/ponble_combat_policy.rpr` — positive and negative source-level assertions.
- `tests/test_ponble_combat_policy.py` — runs the same source through the tree-walk reference runtime and bytecode VM.

The numeric helpers bound combat values to one million to keep integer arithmetic deterministic within the portable range. The implementation uses only the currently documented .rpr surface: `export make`, `export craft`, lists, `kind`, `size`, `each`, `when`, `yield`, calls, `and`, `or`, `not`, arithmetic and `//`. It does not depend on proposed V.E.R.S.E. syntax or reserved tokens.

## Rules represented

| Rule | Reaper policy |
|---|---|
| Input grammar | Only `P`, `K`, `G`, `F`, `D`, `R`; at most ten raw inputs |
| Action admission | Dodge 22 stamina; Parry 20; Fake-Out 14 once per round. P/K move stamina is size-dependent and is deliberately not guessed by this helper. |
| Fake-Out | 14 stamina |
| Stamina | Guard +12; neutral +4; clamp at 100 |
| Parry counter | Greater of 55 or one fifth of incoming base damage; Ren receives +30% |
| Perfect Guard | `G` or `R` during the final 200 ms of the current 780 ms cell; unblockable attacks cannot be perfect-guarded |
| Perfect Guard counter | 120; Ren 156 |
| Anti-spam heat | After three identical P/K/G inputs, each further repeat adds one heat point; standard damage penalty 15% and priority −1 per point; Akira P-containing routes use 10% damage penalty |
| Overdrive | At 100 Momentum, next damage receives +25% and the meter is consumed down to 35 |
| Arena finisher | Final-cell `PKPK` when target HP is strictly below 15% of maximum; 440 damage for Zero-9, 500 for other fighters |
| Desperation | Below 35% HP and a five-input route; current tuning is 280 damage / priority 8. Placeholder character routes are not treated as approved formulas |

## Deliberate exclusions

The current Ponble source and combat contract distinguish implemented behavior from design placeholders. This Reaper profile therefore does **not** invent the sixteen character-specific Desperation formulas, turn provisional values into tournament rules, replace the current 0.78-second cell resolver with a fixed-step simulation, or claim to reproduce the full C++ resolver. Sprite animation, X11 rendering, audio, profile persistence, balance simulation, replay I/O and input timing remain native game responsibilities.

The Reaper Game Engine Policy and Game Forge remain the shared generic game contracts. This module is the Ponble-specific rules profile; it does not fork or replace those systems.

## Acceptance gates

1. The new policy test passes identically on tree-walk and VM.
2. Every exported predicate has positive, negative and boundary cases.
3. Unsupported native constructs fail explicitly; no silent runtime fallback is introduced.
4. DAK validates every host launch and game command independently.
5. The native game remains buildable without Reaper installed; the Reaper policy is an optional, versioned integration layer.
6. Any later native Reaper backend must pass differential combat fixtures before it can replace a C++ resolver path.

A passing policy test demonstrates only the predicates in this module. It is not a claim of full language coverage, complete game-engine parity, frame-accurate simulation or native-kernel execution.
