# Subsystem import review — 2026-12-28

Two standard-library modules were added: SI physical quantities and bounded statistical-mechanics routines.

## Scope
- Explicit dimensions in [kg, m, s, K, mol] order.
- Dimension-safe arithmetic, integer powers and square roots.
- Equipartition energy, Maxwell speed scales, Boltzmann weights, discrete partition sums and entropy.
- Deterministic reference numerics with bounded inputs; not a continuum solver or experimental-data validator.

## License
The source MIT notice is retained in `licenses/physical-quantities-MIT.txt`. Its copyright attribution remains intact as required.

## Validation
Reaper contract tests are included. Numerical reference values were independently checked outside the Reaper runtime. The Reaper interpreter was not available during preparation, so runtime execution remains a CI responsibility.
