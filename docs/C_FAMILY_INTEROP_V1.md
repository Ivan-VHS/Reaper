# C-family interoperability profile v1

**Repository:** `Ivan-VHS/Reaper`  
**Status:** build-and-test conformance layer  
**Production ownership:** unchanged; these examples are ABI fixtures, not new application dependencies.

## Supported surfaces

| Language | Pinned surface | Verification |
|---|---|---|
| C | C17 | CMake, boundary tests, existing assembly and Swift integration |
| C++ | C++20 | CMake target, strict warnings, C ABI wrapper with `std::optional` and `noexcept` |
| C# | C# 12 / .NET 8 | .NET build and P/Invoke tests against a separately built shared C library |
| Objective-C | Clang Objective-C + Foundation | macOS compile-and-run probe |
| Objective-C++ | Clang Objective-C++ / C++20 + Foundation | macOS compile-and-run probe |
| Assembly | GNU AS, NASM and Cortex-M4 Thumb | Existing host ABI and cross-assembly checks |
| Swift | Swift 6 | Existing Swift Package Manager and XCTest checks |

## ABI and safety contract

The only cross-language binary boundary in this fixture is the C ABI declared in `embedded-c/include/ivhs_native.h`. It uses fixed-width `int32_t` values and a caller-owned output pointer. The native function rejects a null output pointer and signed overflow, and does not retain the pointer or allocate memory.

C++ converts the C status result to `std::optional<int32_t>`; C++ exceptions must never cross the C ABI. C# uses `CallingConvention.Cdecl` and explicitly marshals the native one-byte C `bool` with `UnmanagedType.I1`. The C# test covers success, negative operands, overflow and a null native pointer. Objective-C and Objective-C++ probes run inside `@autoreleasepool` and call the same C declaration. No Objective-C object, C++ object, managed object or language-specific exception crosses the C ABI.

The .NET probe loads `ivhs_native_interop`, built as a shared library by CMake. The original static C library remains available to the C, C++ and Swift fixture targets; the shared library does not replace or change product linkage.

## Build and test

```sh
cmake -S examples/native-languages -B build/native-languages -DCMAKE_BUILD_TYPE=Release -DIVHS_C_STANDARD=17
cmake --build build/native-languages --parallel
ctest --test-dir build/native-languages --output-on-failure
cmake --build build/native-languages --target ivhs_native_shared
LD_LIBRARY_PATH="$PWD/build/native-languages" dotnet run --project examples/native-languages/csharp/NativeInterop.csproj --configuration Release
swift test --package-path examples/native-languages
```

The GitHub Actions workflow also compiles and executes the Objective-C and Objective-C++ probes on macOS. Windows MSVC support for the C/C++ fixture is kept separate from the Linux .NET P/Invoke probe.

## Explicitly unclaimed targets

This profile does not claim CUDA, HIP, OpenCL C, C23, Windows x64 assembly, GPU execution, real hardware access or every compiler/ABI combination. Those targets need pinned toolchains, dedicated CI runners and their own conformance evidence before being marked supported. The fixtures do not change Reaper's canonical implementation language or product boundaries.
