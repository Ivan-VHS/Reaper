# Roadmap

## 0.1 — delivered in this archive

- typed integer/ptr surface;
- arithmetic, bitwise operations, comparisons, casts;
- explicit stack memory and pointer offset;
- branches and ABI calls;
- LLVM IR output, native object and executable build;
- Python + C bridge for host integration.

## 0.2 — correctness and usability

- stronger control-flow/dominance analysis;
- source maps and structured diagnostic codes;
- global data, constant byte arrays and string literals;
- target configuration file and reproducible build manifest;
- explicit signed/unsigned integer semantics and overflow policy;
- object-file integration tests for Windows and macOS.

## 0.3 — systems features

- atomics and memory-order model;
- explicit alignment and volatile memory operations;
- SIMD/vector types with target-independent semantics;
- compiler intrinsics with target feature checking;
- linker integration and section placement metadata.

## 0.4 — Reaper-native integration

- register `.ril` as a first-class source kind in Reaper's real project/build model;
- compiler diagnostics wired into Reaper's diagnostic registry and LSP;
- dependency graph, incremental compilation and cache keys;
- build graph support for mixed `.rpr` + `.ril` modules;
- link-time optimization and native artifact packaging.

## 1.0 — target-specific low-level layer

- opt-in target intrinsics for x86-64 and AArch64;
- privileged/interrupt/boot code only through reviewed target modules;
- cross-compiler conformance suite and ABI compatibility matrix;
- stable language and object metadata specification.

A full replacement for every assembler use case requires a separate target-specific layer. RIL 0.1 intentionally does not pretend that portable function-level code can replace boot, interrupt or privileged CPU programming by itself.
