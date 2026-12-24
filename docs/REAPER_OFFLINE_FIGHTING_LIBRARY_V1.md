# Reaper Offline Fighting Policy Library v1

This library adds deterministic, bounded source-level contracts for local two-participant fighting games. It is a Reaper standard-library capability, not a second simulation engine.

## Source entry point

Import the source module at stdlib/offline_fighting.rpr:

    import "stdlib/offline_fighting.rpr" as fighting

    make local_match := fighting["offline_fighting_profile_valid"](60, 2, true, false)
    make frame_budget := fighting["offline_fighting_frame_budget_valid"](60, 16666667, 250000000, 4)

    emit local_match
    emit frame_budget

The policy covers:
- explicit two-player, offline-only match profiles;
- bounded, monotonically ordered local input events;
- replay header and event validation with monotonic sequence and tick checks;
- integer-only combo damage proration;
- 60 Hz-compatible semantic animation metadata;
- Q16.16 stage bounds and two-fighter camera framing;
- fixed-step frame-budget admission.

## Authority and safety boundaries

- The C/C++ game runtime remains authoritative for movement, collision, hit confirmation, health, damage, stun, round state and replay persistence.
- Reaper validates source-level profiles, event sequences and derived values. It does not mutate the game world or access controllers, files, devices, clocks or network services.
- Animation metadata is presentation-only. It cannot apply damage, create hitboxes or trigger audio. Sound/voice event kinds are deliberately rejected.
- This library describes local two-participant play only. Network transport, matchmaking, cloud saves, remote AI and rollback are not part of the contract.
- No parser grammar change is claimed. The language gains a reusable .rpr domain module and tree-walk/VM conformance coverage.

## Verification

    python -m reaper --check tests/offline_fighting_conformance.rpr
    python -m reaper tests/offline_fighting_conformance.rpr
    python -m reaper --engine vm tests/offline_fighting_conformance.rpr
    python -m unittest tests.test_offline_fighting_conformance -v
