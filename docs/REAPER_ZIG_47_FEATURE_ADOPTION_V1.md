# Reaper — Zig 0.17.1: 47-feature adoption map

**Contract:** `reaper.zig-feature-adoption.v1`  
**Toolchain baseline:** Zig **0.17.1**  
**Implementation branch:** `zig/native-abi-2026-12`  
**Authority:** Reaper Semantic Core and versioned source/IR contracts remain authoritative.

## Decision

Adopt the useful systems capabilities behind the current Reaper architecture rather than copying Zig's syntax or creating a second runtime. Reaper remains the language and semantic authority. Zig is an optional native implementation tool for small, target-qualified primitives; its allocator objects, error unions, slices, panic state and runtime objects do not cross the stable C ABI.

The executable vertical slice now covers checked native size arithmetic, alignment and slice ranges, explicit allocation/error handling, defer/errdefer semantics inside Zig, fixed-width integer operations, a four-lane vector operation, atomic fetch-add with explicit memory order, target type-layout queries and C ABI calls. The existing C17 memory kernel uses Zig checked size operations only when `REAPER_ENABLE_ZIG_NATIVE_ABI=ON`; the default remains the existing C implementation.

## The 47 capabilities

The machine-readable registry at [`language/zig-feature-adoption.v1.json`](../language/zig-feature-adoption.v1.json) is the source of truth. It assigns each capability:

- Reaper maturity: `partial`, `planned` or `delegated`;
- Zig adapter maturity: `tested-slice`, `partial` or `not-started`;
- implementation/evidence paths, canonical owner and the next executable acceptance gate.

The 47 entries span memory/allocators, pointer and slice safety, aggregates and layouts, errors and cleanup, compile-time/generic facilities, arithmetic, target profiles, FFI/ABI, concurrency, build and tests. A row marked `tested-slice` means only the bounded adapter behavior has tests; it does **not** mark the Reaper language feature as complete.

## Integration boundary

The main pipeline remains:

`source + syntax profile → lexer/parser → Semantic Core → type/effect/ownership analysis → verified IR → reference runtime / VM / native backend`.

A Zig primitive may be used below this line through a versioned C ABI only after ABI, ownership, failure, target and parity checks. It must not make a Reaper keyword executable by implication. Every language-facing feature is promoted only when the grammar, parser, diagnostics, static semantics, typed IR, tree-walk, VM, native subset and relevant editor/conformance fixtures agree.

Hardware-specific ISA, CPU dispatch, privileged address spaces and inline assembly remain owned by Pytyliki/DAK under their existing boundaries. Reaper owns the source contract, target policy and orchestration.

## Build and verification

From the repository root:

```sh
zig fmt --check zig/build.zig zig/src/root.zig
cd zig && zig build test --summary all && zig build --summary all
zig cc -Izig/include zig/tests/c_abi_smoke.c zig-out/lib/libivhs_reaper_zig.a -o zig-out/reaper-zig-c-abi-smoke
./zig-out/reaper-zig-c-abi-smoke
python -m unittest discover -s tests -p "test_zig_feature_adoption.py" -v
cmake -S . -B build-zig -DREAPER_ENABLE_ZIG_NATIVE_ABI=ON
cmake --build build-zig --target reaper_memory reaper-zig-abi-tests
ctest --test-dir build-zig -R "native-(reaper-zig-c-abi|memory-kernel-v1)" --output-on-failure
```

The opt-in CMake flag is deliberately off by default. A build without Zig keeps the C17 arithmetic fallback. Cross-compilation is only qualified when Zig and the CMake toolchain use the same explicit target triple and the resulting artifact passes target-specific tests.

## Non-claims

This increment does not claim that all 47 features are now available in `.rpr`, that the borrow checker or generic solver is complete, that Reaper is self-hosting, or that every C17/native backend has full semantic parity. The registry records the actual gaps instead of promoting plans or syntax catalogues to implementation.

Zig documentation: [Language Reference](https://ziglang.org/documentation/0.17.1/) · [Overview](https://ziglang.org/learn/overview/).
