# Reaper — Embedded C / Assembly / Swift bridge v1

## Purpose

Reaper remains the owner of language semantics, typed IR and compiler policy. The C17 bridge defines a narrow native-ABI symbol-name boundary only; it does not add a Swift language frontend or claim complete AOT execution. x86-64 Assembly implements the bounded byte-search primitive with a C fallback. Swift consumes the same ABI helper for host-side tooling and diagnostics.

## Build and verify

```sh
cmake -S native/embedded -B build/native-embedded
cmake --build build/native-embedded --parallel
ctest --test-dir build/native-embedded --output-on-failure
cmake -S native/embedded -B build/native-embedded-c -DREPO_ENABLE_X86_64_ASM=OFF
cmake --build build/native-embedded-c --parallel
ctest --test-dir build/native-embedded-c --output-on-failure
swift test --package-path native/embedded
```

The bridge uses the repository's C17 contract and does not own source-language parsing, type rules, semantic lowering or code generation. The SwiftPM target uses the portable C path; the Assembly leaf is an optional Linux x86-64 implementation detail.

## Support boundary

This is a native ABI integration point, not a general Swift or Assembly compiler. Imported modules remain inspect-only until a versioned adapter, runtime, source-map/diagnostic bridge, conformance suite and capability policy exist. No backend parity, self-hosting or privileged host execution is implied.
