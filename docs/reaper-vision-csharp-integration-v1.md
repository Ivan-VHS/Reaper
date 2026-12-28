# Reaper Vision C# runtime integration v1

**Status:** implemented vertical slice; playback and GPU rendering remain planned  
**Runtime:** .NET 10 LTS / C# 14  
**Presentation:** Avalonia 12.2  
**Interop:** existing VHS Polyglot C ABI v1  
**Owner:** Reaper repository; general product semantics remain Reaper-owned

## 1. Ownership

Reaper Vision is a supporting application runtime, not a second general-purpose product language. Reaper continues to own .rpr semantics, application/domain policy, compiler contracts and orchestration. C# owns the desktop presentation shell, managed dependency composition and adapters for third-party media tools. The existing C17/C11 native contracts remain the only in-process cross-language boundary unless a separately versioned ABI is approved.

## 2. Runtime baseline

The managed solution uses .NET 10 LTS, C# 14, nullable reference types, implicit usings, central NuGet package versions, deterministic builds and warnings-as-errors. Avalonia supplies the cross-platform desktop windowing and control layer. Microsoft.Extensions.Hosting supplies dependency injection, configuration, logging and a predictable application lifecycle.

Package versions are centralized under vision/Directory.Packages.props. The solution is restored and built as one unit; individual projects do not float dependencies independently.

## 3. Boundaries and maturity

| Boundary | Responsibility | Current state |
|---|---|---|
| Abstractions | Media, rendering and runtime contracts | Implemented |
| Core | Runtime identity and service registration | Implemented |
| Media.FFmpeg | Bounded FFprobe process and JSON metadata adapter | Implemented |
| Studio | Avalonia app shell and media inspection workspace | Implemented |
| Render backend | GPU/CPU surfaces, shaders, composition and output | Contract only |
| Playback backend | Frame decode, scheduling, audio and synchronization | Planned |
| Timeline/export | Editing graph, effects, transcode and project persistence | Planned |

## 4. Process and security rules

- Launch FFprobe through ProcessStartInfo.ArgumentList. Never compose a shell command string.
- Use an explicit executable path with a predictable default.
- Bound metadata output and diagnostics.
- Enforce an inspection timeout and honor caller cancellation.
- Kill the child process tree on timeout.
- Keep errors typed and preserve useful diagnostics.
- Do not bundle FFmpeg binaries without a reviewed distribution and licensing plan.
- Do not auto-load plugins or execute imported code.

## 5. Native interoperability

VHS Polyglot ABI v1 remains authoritative. C# uses blittable structs, explicit native sizes, UTF-8-owned buffers, explicit Cdecl and NativeLibrary resolution through VHS_POLYGLOT_NATIVE_DIR. Managed objects and exceptions never cross the boundary. The ABI smoke test validates the real C library on Windows, Linux and macOS CI.

NativeAOT exports are not a prerequisite for this managed consumer. A future native-to-managed export surface must be separately versioned, published and tested for each target RID; it must not silently mutate ABI v1.

## 6. Verification

The C# workflow restores, builds and tests the complete solution on Windows, Linux and macOS. The ABI smoke job builds the existing Polyglot C library, runs native C/C++ tests and invokes the C# consumer against the resulting shared library.

Tests include media parser success cases, audio-only media, missing metadata, malformed JSON, invalid durations and ABI descriptor rejection cases. Build or test results must be reported per runner. A CI configuration is not evidence of a passing run until GitHub Actions reports the result.

## 7. Acceptance and roadmap

The first slice is accepted when the application starts, a local file can be selected, FFprobe metadata is shown, malformed and oversized responses fail safely, parser tests pass, and the existing ABI handshake succeeds on all supported CI platforms.

Follow-on work is sequenced as independent vertical slices:

1. Video frame decoding and pooled frame ownership.
2. Audio output provider and clock-master policy.
3. Frame scheduler with bounded queues and backpressure.
4. Software viewport and deterministic rendering tests.
5. GPU device discovery and backend-specific resource lifetime.
6. Color pipeline, HDR and effects graph.
7. Timeline, project persistence and export jobs.
8. Platform package, SBOM, notices and release qualification.

No follow-on capability is considered implemented solely because its interface or roadmap entry exists.
