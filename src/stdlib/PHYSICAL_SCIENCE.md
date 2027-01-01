# Physical quantities and statistical mechanics

This standard-library extension adds SI-aware scalar quantities and a small deterministic statistical-mechanics layer.

- `physical_quantities.rpr` stores values in SI base units and tracks five integer dimensions in `[kg, m, s, K, mol]` order. Addition and subtraction require matching dimensions. Multiplication, division, integer powers and square roots update dimensions explicitly.
- `statistical_mechanics.rpr` provides equipartition thermal energy, Maxwell speed scales, non-negative Boltzmann weights, finite discrete partition functions, Shannon/Gibbs entropy in nats, arithmetic mean and unbiased sample variance.

This is a bounded scalar model, not a complete UCUM parser. Fractional dimensional powers, uncertainty propagation, symbolic algebra, continuous density-of-states integration, collision solvers and stochastic sampling are outside this module. The numerical exponential and logarithm are range-reduced reference implementations; high-precision or safety-critical physics needs an independently validated numerical backend.

All temperatures are absolute kelvin quantities. Energies passed to Boltzmann and partition functions must be non-negative. The module does not represent experimental measurements.
