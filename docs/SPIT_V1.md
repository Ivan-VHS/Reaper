# .SPIT v1 — Unified C# Framework for Reaper

**Product:** .SPIT  
**Assembly:** Reaper.SPIT  
**Owner:** Reaper  
**Implementation:** C# 14 / .NET 10  
**Signature capabilities:** Project Compass, Impact Radar and Roslyn API Radar  
**Consistency substrate:** Atomic State Weave

.SPIT is a small C# framework composed of a stable core assembly, an optional Roslyn extension and a global CLI. It is not a replacement for the Reaper language/compiler and does not create a second Reaper runtime. Its purpose is to make existing .NET workspaces easier to understand, change and govern without silently executing their code.

## 1. Project Compass & Impact Radar

Project Compass is the product's defining capability.

Given a workspace directory or a .sln/.slnx file, it performs bounded static inspection of C# project files and produces one consistent workspace model:

- project paths, SDK declarations and statically declared target frameworks;
- project-to-project references;
- package references and literal versions;
- nearest Directory.Packages.props entries;
- recognized framework usage from the existing ten-entry metadata catalog;
- package-version drift across projects;
- unresolved project references and statically visible dependency cycles;
- projects that do not have a neighboring packages.lock.json file.

The result is a deterministic dependency graph. Package nodes point to the projects that consume them. Project dependency edges point from the referenced project to its consumer, so the graph's topological order matches the dependency-first build direction.

### Impact Radar

Call AnalyzeImpact with a project's workspace-relative path or absolute path. It returns the direct and transitive consumers of that project, ordered by dependency depth.

This gives a practical answer to questions such as:

- Which applications depend on this library?
- Which projects should be included in a change review?
- How far can a package or contract change propagate?
- Is this project a leaf, a shared foundation or a high-blast-radius dependency?

The result contains project paths and impact depth. It does not pretend to know which source-level APIs are semantically affected; that requires compiler/Roslyn-level analysis and is a separate future capability.

### Findings and evolution plan

Every finding has a stable diagnostic code, severity, source path, affected paths and a recommended next action. CreateEvolutionPlan produces reviewable actions with deterministic IDs, a digest of the inspected workspace and a digest of the plan.

The plan does not select a NuGet version on the user's behalf. For package drift, it asks the maintainer to choose a version compatible with the affected target frameworks before alignment. It does not edit project files, install packages or run migrations.

The health score is a transparent heuristic derived from finding severities. It is not a build result, security certification or release gate.

## 2. Static inspection and safety boundary

Project Compass is deliberately read-only:

- it reads .csproj and the nearest Directory.Packages.props as XML data;
- DTD processing is prohibited and the XML resolver is disabled;
- individual project and central package files are limited to 2 MB;
- symlink workspace roots and project files are not followed;
- traversal skips VCS metadata and generated/build folders;
- the number of visited entries, discovered projects and package references is bounded;
- it does not evaluate imported MSBuild targets, conditions, property functions or arbitrary expressions;
- it does not download packages, execute project code or mutate source files.

A solution-file argument selects its containing directory as the scan root. The first version scans bounded .csproj files below that root; it does not evaluate the solution's configuration-specific project selection.

Conditional and dynamically generated references may not be represented in the static graph. Findings must therefore be read as statically visible evidence, not a full MSBuild evaluation.

## 3. Atomic State Weave

Atomic State Weave remains the consistency substrate shared by the managed runtime.

An application model is represented as an immutable typed graph with deterministic SHA-256 identity. A transaction stages changes against a base generation, validates node/edge identity and graph acyclicity, then commits only if the current generation still matches.

Snapshots, node/edge diffs and compare-and-swap restoration preserve explicit change history in the in-memory graph store.

Project Compass uses the same graph primitives to anchor its workspace identity. An evolution plan carries that graph digest, so a plan can be rejected as stale by a host if the workspace is re-inspected and has changed. The current version exposes the binding, but does not yet implement a file-edit apply engine.

## 4. Core assembly and optional integrations

The core public namespace is Reaper.SPIT. The optional Roslyn extension is a separate package, Reaper.SPIT.Roslyn, so consumers that only need workspace inventory and state graphs do not need the compiler-platform dependency. The CLI is a separate global-tool package. The bounded responsibilities are:

| Internal area | Responsibility |
|---|---|
| Project Compass | Workspace inventory, project/package map, findings and recommendations |
| Impact Radar | Direct and transitive dependency blast radius |
| Roslyn API Radar | Optional source-level public API snapshots and compatibility comparison |
| Atomic State Weave | Immutable graph, deterministic identity, transactions and snapshots |
| Service registry | Service construction, lifecycle, cancellation and reverse-order shutdown |
| Framework catalog | Metadata-only detection of external .NET framework usage |
| Project inspector | Safe .csproj and Directory.Packages.props XML inspection |
| Toolchain supervisor | SDK discovery and explicitly authorized dotnet child processes |
| Native UI contract | Declarative UI tree and host-provided renderer interface |
| Protection policy | Data classification and diagnostic redaction |

The five earlier concepts (Conclone, Sobessiod, Bare Pare FE, Palm Tree Tree and Sensitive Injury) are internal responsibilities, not separate runtime products.

## 5. External C# framework integration

The built-in catalog recognizes project metadata for:

- ASP.NET Core and Blazor;
- WPF, Windows Forms and WinUI 3;
- .NET MAUI, Avalonia UI and Uno Platform;
- Entity Framework Core and Microsoft Orleans.

Detection is not implementation. A catalog entry does not install workloads, render an application, run migrations, start a distributed cluster or guarantee API parity.

## 6. .NET toolchain boundary

SpitSdkDiscovery calls the installed dotnet --list-sdks command with a short timeout.

SpitDotnetToolchain supports restore, build, test, run and publish through ProcessStartInfo.ArgumentList. Output is bounded, commands have timeouts, and project execution is denied by default through ISpitExecutionAuthorizer.

The process supervisor is not an operating-system sandbox. Untrusted project code must only run inside a separately configured OS isolation boundary with resource and network policy.

## 7. CLI

The same assembly is exposed through a small CLI client:

~~~sh
dotnet run --project polyglot/csharp/spit-cli/Reaper.SPIT.Cli.csproj -- doctor .
dotnet run --project polyglot/csharp/spit-cli/Reaper.SPIT.Cli.csproj -- impact . src/Core/Core.csproj
dotnet run --project polyglot/csharp/spit-cli/Reaper.SPIT.Cli.csproj -- plan .
dotnet run --project polyglot/csharp/spit-cli/Reaper.SPIT.Cli.csproj -- api snapshot src/Core/Core.csproj --out api-baseline.spit-api.json
dotnet run --project polyglot/csharp/spit-cli/Reaper.SPIT.Cli.csproj -- api compare api-baseline.spit-api.json src/Core/Core.csproj
~~~

`doctor` prints the workspace report, `impact` prints downstream consumers and dependency depth, and `plan` prints the digest-bound review actions. For workspace commands, exit codes are 0 for no warnings/errors, 1 when warnings exist, 2 for errors, and 64 for invalid command usage. API comparison returns 0 for a complete comparison without breaking differences, 3 for breaking differences, and 1 when the scan is incomplete.

## 8. Library API

~~~csharp
using Reaper.SPIT;

var report = SPIT.ExamineWorkspace("./src");

Console.WriteLine(report.ToMarkdown());

var impacted = report.AnalyzeImpact("src/Core/Core.csproj");
foreach (var project in impacted)
{
    Console.WriteLine($"{project.Depth}: {project.ProjectPath}");
}

var plan = report.CreateEvolutionPlan();
Console.WriteLine($"Workspace: {plan.WorkspaceDigest}");
Console.WriteLine($"Plan: {plan.Digest}");
~~~

The same operation is available through a live runtime:

~~~csharp
await using var app = SPIT.CreateBuilder().Build();
var report = app.ExamineWorkspace("./src");
~~~

## 9. Build and verify

From the repository root:

~~~sh
dotnet build polyglot/csharp/spit/Reaper.SPIT.csproj --configuration Release
dotnet run --project polyglot/csharp/spit-smoke/Reaper.SPIT.Smoke.csproj --configuration Release
dotnet build polyglot/csharp/spit-cli/Reaper.SPIT.Cli.csproj --configuration Release
dotnet run --project polyglot/csharp/spit-cli/Reaper.SPIT.Cli.csproj -- doctor polyglot/csharp
~~~

The smoke suite covers deterministic graph identity, transaction conflicts and restoration, dependency impact depth, package-version drift, central package version lookup, static framework detection, DTD rejection, Roslyn snapshot determinism, implementation-only changes, breaking API changes, secret redaction, UI-tree validation, service lifecycle, SDK discovery and deny-by-default tool execution.

The GitHub Actions workflow is configured to run these checks on Linux, Windows and macOS with the .NET 10 SDK. The CI path also builds the optional Roslyn package and verifies snapshot/compare on the core project.


## 10. Official .NET distribution

.SPIT 0.2.0 is prepared as three NuGet packages, the standard package feed used by the .NET CLI:

- `Reaper.SPIT` exposes the core `Reaper.SPIT` C# API.
- `Reaper.SPIT.Roslyn` exposes the optional Roslyn public API snapshot and compatibility API.
- `Reaper.SPIT.Tool` installs the `spit` cross-platform .NET global command.

Install the library into an application:

~~~sh
dotnet add package Reaper.SPIT --version 0.2.0
~~~

Install the optional Roslyn extension and the global tool:

~~~sh
dotnet add package Reaper.SPIT.Roslyn --version 0.2.0
dotnet tool install --global Reaper.SPIT.Tool --version 0.2.0
spit doctor .
spit impact . src/Core/Core.csproj
spit plan .
spit api snapshot src/Core/Core.csproj --out api-baseline.spit-api.json
spit api compare api-baseline.spit-api.json src/Core/Core.csproj
~~~

All packages target .NET 10 and carry the repository's Apache-2.0 license. The core package has no Roslyn dependency; the optional extension adds Microsoft.CodeAnalysis.CSharp 5.13.0. The global tool depends on the core and Roslyn package rather than embedding a second copy of either implementation.

The repository builds all three packages in CI. Publishing is gated by a `spit-v<version>` Git tag and the GitHub Actions secret `NUGET_API_KEY`; see [SPIT NuGet distribution](SPIT_NUGET.md). A tag does not bypass NuGet.org package-ID ownership, validation or acceptance. The source repository and CI workflow prepare a public release but do not impersonate a Microsoft-maintained C# component or modify the C# compiler.

## 11. Roslyn API Radar (0.2.0)

The optional package Reaper.SPIT.Roslyn adds a syntax-level public API baseline and comparison engine. It uses Roslyn C# syntax trees to produce a deterministic JSON snapshot with a SHA-256 digest and then compares that snapshot to the current source tree.

The current member set covers externally visible types, delegates, methods, constructors, properties, indexers, fields, events and enum members. Bodies are removed from signatures so a change confined to a method body is not reported as an API break. Removed or changed API identities/signatures are breaking. Added ordinary public members are informational. A newly added abstract interface or abstract-base contract member is conservatively marked as potentially breaking.

The scanner bounds source-file count, directory traversal and per-file/total bytes; skips VCS/build directories and symbolic links; and marks parse errors, conditional-compilation directives or incomplete scans as incomplete. The CLI supports:

~~~sh
spit api snapshot src/Core/Core.csproj --out api-baseline.spit-api.json
spit api compare api-baseline.spit-api.json src/Core/Core.csproj
~~~

Exit code 0 means no breaking differences were found, 3 means breaking API changes were found, and 1 means the analysis was incomplete. An incomplete result must not pass a compatibility gate.

This is not compiler semantic analysis. It does not evaluate MSBuild, compile items, solution configurations, target-specific define constants, generated source, compiler-synthesized members or referenced assemblies. Projects with conditional compilation are marked incomplete. The result is evidence for code review, not proof of binary compatibility or a full SemVer oracle. See [SPIT API Radar v1](SPIT_API_RADAR_V1.md).

## 12. Maturity and exclusions

The current implementation is a usable static project-inspection and planning slice, not a universal .NET IDE or MSBuild replacement.

Not claimed:

- full MSBuild evaluation or condition/property-function execution;
- exact parsing of solution filters and configuration-specific solution membership;
- full semantic API compatibility analysis, binary metadata compatibility or Roslyn analyzer parity; the optional API Radar is a syntax-level public declaration comparison;
- automatic source/project-file edits or a transactional file-apply engine;
- automatic NuGet version selection, restore, vulnerability feeds or package installation;
- production WPF, WinUI, MAUI, Avalonia or Uno renderers;
- EF Core migrations or Orleans cluster operations;
- operating-system sandbox implementation;
- distributed atomic transactions or durable crash-safe graph storage.

Future automatic changes must use a digest-pinned plan, explicit operator approval, a same-volume backup/restore strategy and post-change validation. Until that is implemented, the evolution plan remains advisory and cannot modify the workspace.
