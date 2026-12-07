# Native & Polyglot Toolchain v1

**Repository:** `Ivan-VHS/Reaper`  
**Status:** opt-in, build-tested interoperability layer  
**C fixture standard:** C17  
**Swift package mode:** Swift 6  
**Primary workstream:** language-engineering

## Purpose

This repository now carries a repeatable toolchain surface for Embedded C,
assembler and Swift code. The support is concrete rather than extension-only:
the repository contains compilable sources, a C ABI, host tests, a freestanding
Cortex-M4 compile target, a Swift Package Manager package, XCTest coverage and a
dedicated GitHub Actions workflow.

## Supported source and build surfaces

| Language | Supported surface | Build and verification |
|---|---|---|
| Embedded C | C17 project fixture; freestanding-compatible C source; fixed-width ABI; explicit overflow and pointer validation | CMake, host compiler, Clang `arm-none-eabi` cross-compile |
| Assembly | GNU AS x86-64 System V; NASM x86-64 System V; GNU Thumb assembly for Cortex-M4 | CMake links host assembly; CI cross-assembles Cortex-M4 source |
| Swift | Swift 6 package, library wrapper, executable sample, XCTest, C module import | Swift Package Manager; C interoperability through the declared C ABI |

The shared fixture lives in `examples/native-languages/`. The authoritative
public declarations are in
`examples/native-languages/embedded-c/include/ivhs_native.h`. The Swift wrapper
imports the C module and uses the same compiled implementation; it does not
duplicate the native calculation.

## Build and test

```sh
cmake -S examples/native-languages -B build/native-languages \
  -DIVHS_C_STANDARD=17 -DCMAKE_BUILD_TYPE=Release
cmake --build build/native-languages --parallel
ctest --test-dir build/native-languages --output-on-failure

swift test --package-path examples/native-languages
swift run --package-path examples/native-languages ivhs-native-demo
```

For the bare-metal fixture, use a Clang toolchain with the ARM embedded target:

```sh
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -ffreestanding \
  -std=c17 -Wall -Wextra -Werror \
  -I examples/native-languages/embedded-c/include \
  -c examples/native-languages/embedded-c/ivhs_native.c \
  -o ivhs-native-cortex-m4.o

clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb \
  -c examples/native-languages/assembly/arm/cortex_m4_barrier.S \
  -o ivhs-cortex-m4-barrier.o
```

The workflow `.github/workflows/native-polyglot-conformance.yml` runs the host
C/assembly tests, the ARM freestanding compile checks and the Swift 6 package
tests. NASM is installed in the host job so the NASM implementation is compiled
and linked rather than silently skipped.

## Repository ownership and safety

Reaper remains the canonical general-purpose language. C17 defines the reviewed native ABI; assembly provides target-specific primitives; Swift is a separately built host/client bridge, not a second Reaper frontend.

These fixtures do not silently change the repository's canonical source
language, product ownership or existing migration boundaries. A foreign module
must remain an explicit adapter or bounded artifact until its supported subset,
source mapping, diagnostics, dependency closure, target ABI, capabilities,
resource limits, isolation policy and conformance evidence have been reviewed.
A successful compiler exit code is not permission to execute untrusted code.

The C/Swift boundary uses the C ABI, not the Swift ABI. No Swift ABI stability
across toolchain versions is claimed. The GNU AS and NASM x86-64 examples use
the System V AMD64 calling convention; they are not Windows x64 examples. The
Cortex-M4 assembly is compile-checked, not run on physical hardware.

The embedded C fixture is freestanding-compatible and performs no allocation,
filesystem, network or privileged operation. The Cortex-M4 barrier fixture is
only assembled; no MMIO, DMA, IRQ, firmware or device write is performed by CI.
Real target access requires the repository's existing capability and recovery
contracts.

## Acceptance boundaries

- Positive, negative, null-pointer and signed-overflow tests pass for the C ABI.
- GNU AS and NASM implementations return the same result through the x86-64 C ABI.
- Cortex-M4 C and Thumb assembly compile for `arm-none-eabi`.
- Swift 6 builds, imports the C module, links the same C implementation and
  passes the positive and overflow XCTest cases.
- Unsupported architectures, calling conventions and Swift platforms remain
  explicit gaps until their own conformance fixtures are added.
