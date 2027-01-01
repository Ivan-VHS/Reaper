# Potreby // Reaper Flow 2027

This adapter owns the planning and control plane for the eight-cell protocol:

- validates two fixed eight-action plans;
- uses cyclic neighbours for all six canonical combo signatures;
- reproduces the native xorshift32 seeded duration sequence;
- creates 5–15 second cell windows with 12–18 micro-moves;
- advances the round by one fixed 60 Hz frame per call;
- closes the round after cell 7.

The native Potreby C++ runtime remains authoritative for movement, collision, damage, hit-stop and frame checksums. Reaper does not duplicate those calculations.

Run the reference-runtime acceptance test from the Reaper repository root:

~~~sh
python -m reaper games/potreby/test_procedural_round_2027.rpr
~~~

A source file in GitHub is not evidence that a local interpreter executed it. The test remains marked unverified until run against the intended Reaper runtime.
