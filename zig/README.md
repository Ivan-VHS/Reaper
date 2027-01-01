# Reaper Zig native adapter

**Toolchain:** Zig 0.17.1  
**ABI:** `ivhs-reaper-zig/1`  
**Role:** opt-in native primitives consumed by Reaper's C17 memory kernel.

This adapter does not replace Reaper syntax, the Semantic Core, the reference
runtime, the VM or the native C17 compiler. Reaper remains the semantic owner.
The adapter provides a bounded C ABI for native mechanisms that can be checked
independently and called without transferring Zig allocator objects, slices,
errors, or other Zig runtime values across the ABI.

## Build and test

From this directory:

```sh
zig fmt --check build.zig src/root.zig
zig build test --summary all
zig build --summary all
zig cc -Iinclude tests/c_abi_smoke.c zig-out/lib/libivhs_reaper_zig.a -o zig-out/reaper-zig-c-abi-smoke
./zig-out/reaper-zig-c-abi-smoke
```

The root C17 build can opt into this adapter with:

```sh
cmake -S . -B build-zig -DREAPER_ENABLE_ZIG_NATIVE_ABI=ON
cmake --build build-zig
ctest --test-dir build-zig -R 'native-(reaper-zig-c-abi|memory-kernel-v1)' --output-on-failure
```

For cross compilation, set `REAPER_ZIG_TARGET` to the same target triple used
by the CMake toolchain. The option is off by default; the existing C17 checked
arithmetic remains the portable fallback when Zig is not selected.

## Implemented native ABI slice

The v1 ABI currently exports:

- checked `size_t` addition and multiplication;
- checked power-of-two alignment and slice-range end calculations;
- checked, wrapping and saturating `i64` addition, plus checked subtraction and multiplication;
- a portable four-lane `f32` vector addition;
- atomic `i64` fetch-add with explicit memory ordering;
- target-specific type size/alignment/bit-width queries and pointer width.

The memory kernel uses the Zig size-add and size-multiply functions, address
alignment, and memory-view slice-range validation when the CMake option is
enabled. The C fallback remains behaviorally equivalent and does not acquire a
Zig build-time dependency.

## ABI rules

- `ivhs_reaper_zig_abi_version()` returns the stable ABI major version.
- Status values are fixed: 0 success, 1 invalid output pointer, 2 overflow,
  3 invalid range, alignment, type id or memory-order value.
- No allocator object, raw Zig slice, error union, panic payload or Zig runtime
  object crosses the C ABI. Memory remains caller-owned.
- Array pointers must reference the documented number of live elements;
  atomic pointers must have natural alignment.
- New exported operations require a C declaration, positive/negative/boundary
  tests and an ABI compatibility review.

## Relationship to the 47-feature adoption map

See [Reaper Zig 47-Feature Adoption v1](../docs/REAPER_ZIG_47_FEATURE_ADOPTION_V1.md)
and the machine-readable [feature registry](../language/zig-feature-adoption.v1.json).
Those records distinguish the native adapter's working primitives from Reaper
source-language syntax, compiler/VM parity and target-owned mechanisms. A native
ABI helper does not by itself make the equivalent Zig syntax available in
`.rpr` programs.
