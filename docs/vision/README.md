# Reaper Vision — C# runtime

Reaper Vision is a supporting C# desktop and media runtime inside Reaper. Reaper remains the canonical language for general product logic and policy. This runtime owns the desktop presentation, media-tool integration and managed orchestration surfaces; it does not replace Reaper semantics or absorb domain-owned native mechanisms.

## Implemented vertical slice

- .NET 10 LTS and C# 14 with nullable reference types, analyzers and warnings-as-errors.
- Central NuGet package management and one solution for all Vision projects.
- Avalonia desktop shell using the Reaper/MORA dark visual direction.
- Microsoft Generic Host for dependency injection, configuration, logging and application lifecycle.
- Typed media and renderer contracts that keep backend implementations replaceable.
- An FFprobe adapter that inspects local media using safe argument lists, bounded output, timeout, cancellation and process-tree cleanup.
- Parser tests for video/audio streams, rational frame rates, malformed JSON, invalid duration and absent metadata.
- Existing VHS Polyglot C ABI smoke test upgraded to the .NET 10 toolchain.
- CI that restores, builds and tests the managed solution on Windows, Linux and macOS, then exercises the C# consumer against the real C ABI.

## Run

Install the .NET 10 SDK and FFmpeg tools. The application uses ffprobe for metadata inspection; it does not bundle FFmpeg binaries.

~~~sh
dotnet restore vision/Reaper.Vision.sln
dotnet build vision/Reaper.Vision.sln -c Release --no-restore
dotnet test vision/Reaper.Vision.sln -c Release --no-build
dotnet run --project vision/apps/Reaper.Vision.Studio/Reaper.Vision.Studio.csproj -c Release
~~~

On Windows, configure the executable path in appsettings.json or with the environment variable Media__FFmpeg__FfprobePath. On Linux and macOS, the default executable name is ffprobe and must be available on PATH.

## Boundaries and current maturity

The desktop application and metadata-inspection vertical slice are implemented. The GUI is not yet a video playback engine: frame decoding, audio output, GPU surfaces, the render graph, timeline editing and export are extension points for later verified slices. No GPU or codec capability is claimed until an actual backend and hardware test report exist.

The FFprobe adapter launches the configured executable without a command shell. It does not download binaries, execute media files, or load third-party plugins. Output size and execution time are bounded. The C# smoke consumer continues to use the repository's existing versioned C ABI; it does not create a second cross-language ABI.

## Project map

- Reaper.Vision.Abstractions — media, render and runtime contracts.
- Reaper.Vision.Core — runtime identity and service registration.
- Reaper.Vision.Media.FFmpeg — FFprobe process adapter and bounded JSON parser.
- Reaper.Vision.Studio — Avalonia desktop shell.
- Reaper.Vision.Media.Tests — parser and malformed-input regression tests.

The next vertical slices are frame decoding and audio/video synchronization, a real software viewport, GPU backend discovery, and controlled transcode/export jobs. Each must arrive with platform-specific tests and evidence.
