# CROWN//FOUR · Reaper gameplay contract

The DAK native C++ module owns authoritative board legality, legal move generation,
attack detection and checkmate. This Reaper module provides the versioned puzzle
progress envelope, the authored four-move solution and the canonical forced
opponent replies for workflow, rehearsal and cross-runtime conformance.

Canonical light moves (row-major 5×5 square indices):
1. C4 → E4 (7 → 9), dark reply A5 → B5 (0 → 1)
2. C2 → C4 (17 → 7), dark reply B5 → A5 (1 → 0)
3. C4 → A4 (7 → 5), dark reply A5 → B5 (0 → 1)
4. E4 → B4 (9 → 6), checkmate

The contract is puzzle-line validation, not a second chess rules engine.
The CROWN//FOUR C++ test remains the source of truth for actual legal moves,
check detection and the final mate certificate.

Run `reaper tests/crown_four_rules.rpr` from the repository root.
