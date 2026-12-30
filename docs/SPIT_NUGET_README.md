# .SPIT

**Project Compass, Impact Radar and Roslyn API Radar** for .NET workspaces.

.SPIT is a read-only engineering companion for C# teams. It maps project and package dependencies, shows the downstream blast radius of a project change, and compares public API snapshots to catch source-visible breaking changes before they ship. Atomic State Weave supplies deterministic graph identity and generation-checked state changes.

It does not evaluate arbitrary MSBuild logic, execute inspected project code or edit project files.

## Install the core library

```sh
dotnet add package Reaper.SPIT --version 0.2.0
```

Use Project Compass and Impact Radar from C#:

```csharp
using Reaper.SPIT;

var report = SPIT.ExamineWorkspace("./src");
Console.WriteLine(report.ToMarkdown());

foreach (var consumer in report.AnalyzeImpact("src/Core/Core.csproj"))
{
    Console.WriteLine($"{consumer.Depth}: {consumer.ProjectPath}");
}

var plan = report.CreateEvolutionPlan();
Console.WriteLine(plan.Digest);
```

## Add public API compatibility analysis

Install the optional Roslyn extension:

```sh
dotnet add package Reaper.SPIT.Roslyn --version 0.2.0
```

Capture an API baseline and compare the current source against it:

```csharp
using Reaper.SPIT.Roslyn;

var baseline = SpitApiRadar.AnalyzeProject("src/Core/Core.csproj");
File.WriteAllText("api-baseline.spit-api.json", baseline.ToJson());

var reviewedBaseline = SpitApiSnapshot.Read("api-baseline.spit-api.json");
var current = SpitApiRadar.AnalyzeProject("src/Core/Core.csproj");
var comparison = SpitApiRadar.Compare(reviewedBaseline, current);

Console.WriteLine(comparison.ToMarkdown());
if (!comparison.IsComplete)
    throw new InvalidOperationException("API analysis is incomplete.");
if (comparison.BreakingChangeCount > 0)
    throw new InvalidOperationException("Public API compatibility check failed.");
```

The snapshot has a versioned JSON format and SHA-256 digest. It records public/protected types and common members, including methods, constructors, properties, indexers, fields, events, delegates and enum members. Method bodies are excluded from signatures so implementation-only edits do not count as API changes. Removed or changed members are breaking; adding an abstract interface/abstract-base contract member is conservatively treated as potentially breaking.

## Install the command-line tool

```sh
dotnet tool install --global Reaper.SPIT.Tool --version 0.2.0
```

Use the same analysis from the command line:

```sh
spit doctor .
spit impact . src/Core/Core.csproj
spit plan .
spit api snapshot src/Core/Core.csproj --out api-baseline.spit-api.json
spit api compare api-baseline.spit-api.json src/Core/Core.csproj
spit --help
```

API comparison exit codes: 0 means no breaking differences were found, 3 means breaking changes were found, and 1 means the analysis is incomplete and cannot prove compatibility.

## What makes it useful

- **Project Compass:** bounded inventory of C# projects, target frameworks, project references, PackageReference entries and central package versions.
- **Impact Radar:** direct and transitive consumers of a selected project, ordered by dependency depth.
- **Dependency findings:** statically visible version drift, unresolved project references, dependency cycles, floating versions and missing lock files.
- **Roslyn API Radar:** deterministic public API snapshots, checked baseline loading, signature comparison and stable breaking-change codes.
- **Digest-bound evolution plan:** stable action identifiers and workspace/plan digests for human-reviewed follow-up.
- **Atomic State Weave:** deterministic immutable graph identity, compare-and-commit transactions, snapshots and diffs.

## Safety and scope

Project Compass and API Radar inspect source and project metadata as data. They never execute the inspected project or apply edits. API Radar is a conservative syntax-level check, not a full semantic compilation: it does not evaluate MSBuild imports, project conditions, solution configurations or target-specific preprocessor symbols. It marks conditional-compilation cases and other bounded-analysis failures as incomplete instead of claiming compatibility. Treat findings as review evidence, not as a complete binary-compatibility guarantee.

The core package remains independent of Roslyn. The Roslyn extension adds Microsoft.CodeAnalysis.CSharp 5.13.0 only when API analysis is needed. All packages target **.NET 10**; the global tool requires the .NET 10 runtime.

## Source and full specification

- [Source repository](https://github.com/Ivan-VHS/Reaper)
- [SPIT v1 specification](https://github.com/Ivan-VHS/Reaper/blob/main/docs/SPIT_V1.md)
- [Roslyn API Radar specification](https://github.com/Ivan-VHS/Reaper/blob/main/docs/SPIT_API_RADAR_V1.md)
- [NuGet distribution and release process](https://github.com/Ivan-VHS/Reaper/blob/main/docs/SPIT_NUGET.md)

Licensed under Apache-2.0.
