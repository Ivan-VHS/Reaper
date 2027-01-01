# Rift Warden — Reaper typed-rules contract v1

**Status:** source-authoring contract for a future canonical `.rpr` rules module. The C11 fusion core remains the executable gameplay authority until Reaper conformance is implemented and proven.

## Constants to keep in sync

| Symbol | Value | Meaning |
|---|---:|---|
| `tick_hz` | 60 | authoritative simulation rate |
| `beat_interval_ticks` | 48 | rhythm phase period |
| `warden_attack_interval_ticks` | 36 | deterministic counterattack cadence |
| `boss_phase_interval_ticks` | 96 | Solid/Echo vulnerability phase period |
| `boss_seals` | 6 | successful phase-locked hits required to win |
| `beat_window` | ticks 0–3 and 45–47 | inclusive pulse windows in each 48-tick cycle |
| `boss_angle_tolerance_q16` | 2600 | maximum angular distance for a Warden hit |
| `attack_angle_tolerance_q16` | 1800 | maximum angular distance for the Warden counterattack |

## Required typed operations

A future Reaper module should expose pure operations for:

1. computing beat phase from an unsigned tick;
2. computing the Warden's expected vulnerability phase;
3. computing seeded boss and attack angles with explicit unsigned-width semantics;
4. evaluating a candidate pulse without mutating external state;
5. applying exactly one seal transition after rhythm, phase and angle all match;
6. rejecting ABI/version mismatches and invalid action bits.

The Reaper source should use typed integers for tick/angle/resource values. Floating-point geometry belongs to presentation only. The C11 adapter may consume a verified Reaper artifact, but neither runtime may independently advance the same encounter.

## Conformance vectors

- Tick 48 is a beat-window candidate; tick 44 is not.
- The boss vulnerability phase changes at ticks 96, 192, 288, ...
- Warden counterattack events occur at ticks 36, 72, 108, ...
- A beat pulse must leave the player in the Warden's vulnerable phase before it can remove one seal.
- Six valid strikes transition `boss_hp: 6 → 0` and `outcome: running → won`.
- A wrong phase, out-of-window pulse or angle miss leaves `boss_hp` unchanged.

## Delivery rule

Do not write a second `.rpr` implementation and label it executable before the Reaper parser, typed FlowIR, lowering path and native C17 backend can verify these vectors. Once implemented, add the vectors to Reaper conformance and compare the artifact against `tests/test_arcade1b_fusion.c` in DAK.
