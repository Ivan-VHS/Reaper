# Reaper arithmetic sequence migration receipt v1

**Status:** PARTIAL — additional pure sequence operations are implemented in Reaper.
**Target:** `migration/pure_algorithms/arithmetic_sequences.rpr`
**Compatibility source retained:** `reaper/arithmetic.py`
**Related prior slice:** `migration/pure_algorithms/arithmetic_core.rpr`

## Ported operations

This slice represents the Python reference operations for product, accumulation, elementwise addition/multiplication, cross multiplication, Cartesian product, pair/couple/fuse, integer factorization and aggregation (count, sum, product, mean, minimum, maximum). The tests mirror the current Python happy-path fixtures and add empty-sequence and factorization-of-one cases.

## Not yet ported or parity-qualified

- Python accepts list, tuple and range inputs; the Reaper module currently uses lists.
- Python exception classes/messages are not yet mapped one-to-one to Reaper diagnostics.
- Python's `expand`, `compute`, `exponentiate` and `convolve` are outside this slice. In particular, `convolve` uses `math.fsum`; replacing that with ordinary addition would change numerical behavior.
- Very large Python arbitrary-precision integers and 100,001-item collection tests have not been matched to Reaper resource bounds.
- No differential runner or clean-host parity test has been executed in this run.

## Retirement gate

Keep `reaper/arithmetic.py` and its runtime builtin registrations until list/tuple/range compatibility, numeric edge cases, error mapping, finite-number behavior, arbitrary-precision limits and collection resource budgets have differential coverage. The Reaper tests must execute in CI and the public runtime callers must be switched before Python code is retired.
