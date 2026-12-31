# VHS Polyglot ABI v1

A language-neutral interoperability boundary for modules written in **C11, C++17/20 and C# (.NET 10+)**. Implementation language is a module-local choice; the host depends on the versioned contract, memory ownership, capabilities and observable behavior.

This is an additive kit. It does not rewrite existing code, replace the repository's canonical language, or make all three toolchains mandatory for normal product builds. Existing architecture, real-time constraints and repository-specific language ownership remain authoritative.

## Included

- include/vhs_polyglot.h: stable C ABI and versioned module descriptor.
- src/vhs_polyglot.c: ABI negotiation, descriptor checks and stable status names. No allocation or mutable global state.
- cpp/vhs_polyglot.hpp: thin C++ convenience wrapper; C++ types never cross the ABI.
- csharp/: .NET 10 / C# 14 P/Invoke consumer for the same native boundary.
- csharp/spit/: the single-assembly `Reaper.SPIT` managed C# framework.
- csharp/spit-smoke/: dependency-free executable conformance smoke checks for .SPIT.
- csharp/spit-cli/: the `spit doctor`, `spit impact` and `spit plan` command-line client over the same assembly.
- tests/: C and C++ positive, negative and layout checks.
- .github/workflows/polyglot-contract.yml: C/C++/C# smoke matrix for Windows, Linux and macOS.

## Boundary contract

1. The C ABI is the sole in-process cross-language boundary. Export unmangled extern "C" functions with an explicit calling convention. Never export C++ classes, templates, STL containers, exceptions or compiler-specific C++ types.
2. Use fixed-width public scalars (uint32_t, int32_t, uint64_t). This ABI is process-local, not a wire format.
3. Version public structs with abi_version and struct_size; reject unsupported versions and undersized layouts before reading later fields.
4. Keep allocation ownership with the allocating module. Prefer caller-owned buffers or opaque handles. Never free native allocations with the .NET GC or managed allocations with free().
5. Boundary strings are UTF-8, NUL-terminated and borrowed for the duration of the call unless ownership/lifetime are explicitly documented. Buffer APIs also carry lengths.
6. Catch C++ and C# exceptions before crossing the C ABI. Return stable status codes; never unwind through a foreign frame.
7. C# uses blittable structs, IntPtr/nint, explicit buffer lifetime and CallingConvention.Cdecl. Do not pass managed strings, objects, delegates or GC handles as implicit ABI fields.
8. Specify thread-safety, call overlap, cancellation and shutdown behavior per module. The base ABI does not imply thread safety.
9. Unknown modules and capabilities are denied by default. A host must apply trust, allowlist, sandbox, resource and permission policy before loading code.
10. A compiler being installed or a file compiling is not proof of a verified adapter. Require ABI, behavior, boundary and platform conformance evidence.

| Language | Participation |
|---|---|
| C11 | Reference ABI and native interface |
| C++17/20 | Native implementation behind a C ABI facade |
| C# / .NET 10+ | Managed consumer via P/Invoke; NativeAOT exports only after target-specific publishing and ABI tests |

A managed C# assembly is not an ordinary native DLL. Use P/Invoke for managed-to-native calls, or verified NativeAOT shared-library exports for native-to-C# calls. Otherwise use a versioned out-of-process protocol.

## .SPIT — one managed C# framework

`.SPIT` is the unified C# framework for Reaper, shipped as one `Reaper.SPIT` assembly targeting .NET 10 / C# 14. Its signature capability is **Project Compass & Impact Radar**: inspect a .NET workspace as data, map project/package dependencies, trace direct and transitive blast radius, detect statically visible package-version drift and missing project references, then create a deterministic digest-bound evolution plan. **Atomic State Weave** supplies the immutable graph, optimistic generation-checked transactions, snapshots, diffs and restore.

The earlier Conclone, Sobessiod, Bare Pare FE, Palm Tree Tree and Sensitive Injury concepts are internal responsibilities in this one assembly, not separate runtime products. The catalog detects project references to ASP.NET Core, Blazor, WPF, Windows Forms, WinUI 3, .NET MAUI, Avalonia, Uno Platform, Entity Framework Core and Microsoft Orleans. Detection is metadata-only; it is not framework implementation or API parity.

Project inspection treats `.csproj` as untrusted XML data (DTD disabled, resolver disabled and a 2 MB limit). The official `dotnet` command runner uses argument arrays, bounded output, timeouts and a deny-by-default authorization interface. Process supervision is not an OS sandbox. The native UI surface is an immutable description plus a host-provided backend contract; no cross-platform renderer is claimed.

See [the .SPIT v1 specification](../docs/SPIT_V1.md).

Build the framework and CLI, run the package-free smoke suite, and inspect the C# workspace:

~~~sh
dotnet build polyglot/csharp/spit/Reaper.SPIT.csproj --configuration Release
dotnet run --project polyglot/csharp/spit-smoke/Reaper.SPIT.Smoke.csproj --configuration Release
dotnet build polyglot/csharp/spit-cli/Reaper.SPIT.Cli.csproj --configuration Release
dotnet run --project polyglot/csharp/spit-cli/Reaper.SPIT.Cli.csproj -- doctor polyglot/csharp
~~~

## Build and test

~~~sh
cmake -S polyglot -B build/polyglot -DCMAKE_BUILD_TYPE=Release
cmake --build build/polyglot --config Release --parallel
ctest --test-dir build/polyglot -C Release --output-on-failure
~~~

With the .NET 10 SDK installed, run the C# interop check:

~~~sh
VHS_POLYGLOT_NATIVE_DIR="$PWD/build/polyglot/managed-native" \
  dotnet run --project polyglot/csharp/VhsPolyglot.Smoke.csproj --configuration Release
~~~

## Registering a real module

Assign a stable module ID/version; add a repository-owned descriptor and versioned C ABI header; keep private implementation in its natural language; document ownership, effects, capabilities, threading, cancellation, shutdown and resource bounds; add positive, negative, malformed-input, boundary, layout and deterministic tests. Record toolchains actually found and targets actually tested. Missing toolchains are "not installed" or "skipped", never a passing check.

The smoke implementation validates the common ABI handshake only. It is not a generic plugin loader, sandbox, permission broker or proof that arbitrary foreign code is safe to execute.
