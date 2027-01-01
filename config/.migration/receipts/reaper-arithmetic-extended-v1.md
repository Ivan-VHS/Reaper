# Reaper arithmetic extended migration receipt v1

**Status:** PARTIAL — multiply, compute, scale, amplify, expand, exponentiate and linear convolution are now represented in Reaper.
**Target:** `migration/pure_algorithms/arithmetic_sequences.rpr`
**Compatibility source retained:** `reaper/arithmetic.py`

## Ported in this slice

- `multiply`, `compute` with add/subtract/multiply/divide/power, `scale`, `amplify`, `expand` and `exponentiate`.
- Linear convolution with output length (n+m-1), validated non-empty finite inputs, and a Neumaier compensated summation pass for each output sample.
- Regression fixtures cover integer/floating calculations, sequence order, zero repetition, fractional kernels, a single-tap kernel and rejected invalid inputs.

## Deliberate compatibility limits

- Reaper's compute API requires the operation argument; Python's public default `operation="multiply"` has not been reproduced as a defaulted parameter.
- `expand` and `convolve` enforce a Reaper resource cap of 1,000,000 output items. Python has no matching explicit cap.
- Neumaier compensated summation is numerically robust but is not a proof of bit-for-bit equality with Python `math.fsum` for every possible input. Differential tolerances and adversarial summation vectors are still required.
- Reaper's number-kind distinction cannot reproduce the Python int-versus-float type split exactly, and Python arbitrary-precision integer overflow behavior is not equivalent to the current runtime numeric model.
- The fixture is authored for CI but has not yet been observed executing successfully.

Keep `reaper/arithmetic.py` as the compatibility reference until all arithmetic fixtures execute, differential tests pass for finite edge cases and numerical stability, API defaults and tuple/range semantics are resolved, and production runtime callers are switched.
