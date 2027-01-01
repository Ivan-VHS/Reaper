# Reaper capability ports v1

A source-neutral registry for capability routing, ABI checks, dependency readiness, explicit-effect gating, and local-first decision/evidence policies.

Reaper owns pure policy and deterministic calculations. Host adapters own device access, OS calls, persistence, media rendering, and remote mutations. Those boundaries are explicit and are not represented as Reaper-only runtime features.

Run the conformance fixture from the repository root:

```sh
python -m reaper ecosystem/ports/v1/tests/ports_conformance.rpr
```
