# RIFT WARDEN Reaper Policy

This package is the Reaper-owned configuration and action-admission contract for the DAK game RIFT WARDEN.

Reaper does not simulate the duel, authoritatively confirm contact, calculate damage or change health. The C17 game runtime in DAK remains the only authority for those outcomes.

## What the policy validates

- Fixed 120 Hz timing profile and three-frame input buffer.
- Player and Warden root anchors at (0,0,0) and (0,0,-4.5m).
- Perfect and normal parry, perfect shift, counter and strike-startup windows.
- Attack timeline bounds and consistency between unblockable flags and attack shape.
- Shift variant matching for high, thrust, sweep, projectile and unblockable attacks.
- Legal fixed-duel actions and forbidden locomotion actions.
- Boss phase and health-band consistency.

## Files

- fixed_duel_policy.rpr — exported policy validators.
- fixed_duel_policy_tests.rpr — executable assertions.

## Validation

From the Reaper repository root:

~~~sh
python -m reaper --check applications/rift_warden/fixed_duel_policy.rpr
python -m reaper --check applications/rift_warden/fixed_duel_policy_tests.rpr
python -m reaper applications/rift_warden/fixed_duel_policy_tests.rpr
python -m reaper --engine vm applications/rift_warden/fixed_duel_policy_tests.rpr
~~~

The Python command is the current compatibility-host invocation already used by the repository's CI. The canonical policy and test artifacts remain Reaper .rpr sources.
