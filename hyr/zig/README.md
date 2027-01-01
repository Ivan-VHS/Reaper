# HYR Zig conformance module

The Reaper-owned HYR tree keeps the C17 runtime authoritative and uses this Zig 0.17.1 module to independently check fixed-point arithmetic and AABB contact decisions.

## Checks

- Saturating signed Q16.16 addition and subtraction.
- Multiplication and division with truncation toward zero.
- Explicit division-by-zero rejection.
- Deterministic AABB overlap, edge-touch and tie-breaking rules.

Run:

```sh
zig fmt --check hyr/zig/src/hyr.zig
zig test hyr/zig/src/hyr.zig
```

C17 remains the engine ABI and world owner. Zig is an optional conformance/native implementation layer, not a parallel world runtime.
