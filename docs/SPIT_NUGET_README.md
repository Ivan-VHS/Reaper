# .SPIT

**Project Compass & Impact Radar** for .NET workspaces.

.SPIT is a read-only architecture reconnaissance tool. It maps C# projects, project references, NuGet package usage and central package versions; detects statically visible dependency risks; calculates direct and transitive change impact; and emits a deterministic review plan.

It does not execute inspected project code or edit project files.

## Install the library

```sh
dotnet add package Reaper.SPIT --version 0.1.0
```

Use it from C#:

```csharp
using Reaper.SPIT;

var report = SPIT.ExamineWorkspace("./src");
Console.WriteLine(report.ToMarkdown());

var impact = report.AnalyzeImpact("src/Core/Core.csproj");
foreach (var consumer in impact)
{
    Console.WriteLine($"{consumer.Depth}: {consumer.ProjectPath}");
}

var plan = report.CreateEvolutionPlan();
Console.WriteLine(plan.Digest);
```

## Install the command-line tool

```sh
dotnet tool install --global Reaper.SPIT.Tool --version 0.1.0
```

Inspect a workspace:

```sh
spit doctor .
spit impact . src/Core/Core.csproj
spit plan .
spit --help
```

Upgrade or remove the tool:

```sh
dotnet tool update --global Reaper.SPIT.Tool
dotnet tool uninstall --global Reaper.SPIT.Tool
```

## What makes it useful

- **Project Compass:** bounded inventory of C# projects, target frameworks, project references, PackageReference entries and central package versions.
- **Impact Radar:** direct and transitive consumers of a selected project, ordered by dependency depth.
- **Dependency findings:** statically visible version drift, unresolved project references, dependency cycles, floating versions and missing lock files.
- **Digest-bound evolution plan:** stable action identifiers and workspace/plan digests for human-reviewed follow-up.
- **Atomic State Weave:** deterministic immutable graph identity, compare-and-commit transactions, snapshots and diffs.

## Safety and scope

Project inspection is static and read-only. The first release does not evaluate arbitrary MSBuild imports, conditions or property functions, does not provide Roslyn semantic API impact analysis, does not select package versions, and does not apply edits. Findings describe statically visible evidence and are not a build or security certification.

The package targets **.NET 10**. The CLI global tool requires the .NET 10 runtime.

## Source and full specification

- [Source repository](https://github.com/Ivan-VHS/Reaper)
- [SPIT v1 specification](https://github.com/Ivan-VHS/Reaper/blob/main/docs/SPIT_V1.md)
- [NuGet distribution and release process](https://github.com/Ivan-VHS/Reaper/blob/main/docs/SPIT_NUGET.md)

Licensed under Apache-2.0.
