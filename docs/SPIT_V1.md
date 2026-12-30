# .SPIT v1 — Unified C# Framework for Reaper

**Product:** `.SPIT`  
**Assembly:** `Reaper.SPIT`  
**Owner:** Reaper  
**Implementation:** C# 14 / .NET 10  
**Initial status:** managed implementation slice; smoke suite added, execution pending CI  
**Signature feature:** Atomic State Weave

`.SPIT` is one managed C# framework. It brings state, service lifecycle, declarative native UI descriptions, framework discovery, protection policies and the .NET command toolchain behind one public entry point.

It is not a replacement for the Reaper language or compiler. It does not create a second Reaper runtime, and it does not reimplement external .NET frameworks.

## 1. The signature feature — Atomic State Weave

Atomic State Weave is the framework's defining operation.

An application is represented as one immutable, typed graph of nodes and directed dependencies. Nodes can describe state, services, UI surfaces, data contracts, events, operations or external framework requirements.

A transaction starts from a committed graph generation, stages a new graph, validates the whole graph and attempts one compare-and-commit operation:

1. Read the current immutable snapshot and its generation.
2. Stage node and edge changes without mutating committed state.
3. Validate endpoint identity, uniqueness and acyclic execution order.
4. Calculate deterministic SHA-256 identities over canonical graph content.
5. Commit only if the original generation is still current.
6. On a stale generation, reject the transaction with `SPIT-E1101`.
7. Retain the previous immutable snapshot for explicit restoration.

This gives the managed framework a single consistency boundary for its own application model. It does not claim distributed transactions across databases, external framework runtimes, operating systems or remote services. External effects must be represented as explicit operations and require separate host authorization and compensation policy.

### Why it is recognizable

The same graph identity is independent of insertion order. Two equivalent graphs produce the same digest, so builds, previews, review diffs and state checkpoints can refer to a stable application identity.

`SpitSnapshotDiff` reports added, removed and changed nodes as well as added and removed dependency edges. Snapshot restoration is compare-and-swap guarded: an operator cannot silently overwrite a newer generation.

## 2. One assembly, bounded internal responsibilities

The public namespace is `Reaper.SPIT`. The runtime exposes the SDK inventory and authorized dotnet toolchain through the same application object. Internal implementation files are part of one assembly, not separately shipped peer frameworks.

| Earlier concept | Internal responsibility |
|---|---|
| Conclone | Immutable nodes, snapshots, graph identity and state diffs |
| Sobessiod | Service registry, lifecycle, cancellation and runtime composition |
| Bare Pare FE | Declarative UI tree and native renderer interface |
| Palm Tree Tree | Deterministic graph, dependency validation and topological ordering |
| Sensitive Injury | Data classification and diagnostic redaction |
| C# Forge | SDK discovery, project inspection, external framework catalog and dotnet command supervision |

No second scheduler, object store, compiler or UI runtime is introduced by these internal capabilities.

## 3. External C# framework integration

The built-in catalog recognizes project references for:

- ASP.NET Core
- Blazor
- WPF
- Windows Forms
- WinUI 3
- .NET MAUI
- Avalonia UI
- Uno Platform
- Entity Framework Core
- Microsoft Orleans

The first implementation detects these projects through SDK declarations, project properties and NuGet package references.

**Detection is not framework implementation.** A catalog entry does not install an SDK, prove a platform workload exists, generate a UI backend, execute a database migration or establish compatibility with every version of the framework. Those capabilities need independently versioned adapters and target conformance.

The catalog is intentionally metadata-only and dependency-free. It can grow without giving `.SPIT` ownership of the external frameworks.

## 4. Project inspection

`SpitProjectInspector` reads `.csproj` files as data.

- XML DTD processing is prohibited.
- XML resolver is disabled.
- Project files over 2 MB are rejected.
- Symbolic-link project files are rejected.
- SDK, declared properties, package references and target frameworks are extracted.
- Inspection never invokes MSBuild or evaluates imported project targets.

MSBuild evaluation is a separate, explicit toolchain operation. The basic inspector is not a complete MSBuild project evaluator.

## 5. .NET toolchain boundary

`SpitSdkDiscovery` calls the locally installed `dotnet --list-sdks` command with a short timeout.

`SpitDotnetToolchain` supervises official `dotnet` commands using `ProcessStartInfo.ArgumentList`; it does not invoke a shell. Output is bounded and commands have a configured timeout.

Supported operations in v1:

- `restore`
- `build`
- `test`
- `run`
- `publish`

Project execution is **denied by default** through `ISpitExecutionAuthorizer`. A host must explicitly authorize a project and operation. The supervisor validates the project path and controls process lifetime, but it is not an operating-system sandbox. Untrusted project code must only run inside a separately configured OS isolation boundary with resource and network policy.

## 6. Native UI boundary

`SpitUiTree` provides a declarative, immutable UI description with unique IDs, a maximum node count and maximum nesting depth. `ISpitUiBackend` is the platform boundary.

The assembly does not include an invented cross-platform renderer. A Windows, Linux or macOS implementation must use the host's existing native windowing/compositor infrastructure and pass platform-specific rendering, input, accessibility and lifecycle tests.

No HTML, CSS or JavaScript is required by the `.SPIT` runtime.

## 7. Reaper integration boundary

The existing `polyglot/csharp` smoke consumer uses the repository's versioned C ABI for managed-to-native interoperability.

`.SPIT` remains a managed .NET assembly. It must not be loaded as if it were an ordinary native DLL. Use P/Invoke for managed-to-native calls, verified NativeAOT exports only after ABI tests, or a versioned out-of-process protocol.

Hyter remains Reaper's existing framework descriptor planner and deterministic plan publisher. `.SPIT` does not rename, replace or duplicate Hyter. The C# framework consumes the existing integration boundary and keeps its own managed application graph.

## 8. Public API sketch

~~~csharp
using Reaper.SPIT;

await using var app = SPIT.CreateBuilder()
    .AddService(() => new ProjectService())
    .WithProtectionPolicy(SpitProtectionPolicy.Default)
    .Build();

using (var transaction = app.Graph.BeginTransaction())
{
    transaction
        .Add(SpitNode.Create("project", SpitNodeKind.Data, "project/v1"))
        .Add(SpitNode.Create("build", SpitNodeKind.Service, "build/v1"))
        .Connect("project", "build", "input");

    var result = transaction.Commit();
    if (result.Status != SpitCommitStatus.Committed)
        throw new InvalidOperationException(result.Diagnostics[0].Message);
}

await app.StartAsync();
~~~

The UI backend and explicit command authorizer are host-provided. No untrusted source is executed by constructing a graph or inspecting a project.

## 9. Build and verify

From the repository root:

~~~sh
dotnet build polyglot/csharp/spit/Reaper.SPIT.csproj --configuration Release
dotnet run --project polyglot/csharp/spit-smoke/Reaper.SPIT.Smoke.csproj --configuration Release
~~~

The smoke project has no third-party test packages. It checks deterministic graph identity, valid and invalid graph commits, stale transaction rejection, snapshot diff and restoration, all ten metadata detections, DTD rejection, secret redaction, UI-tree validation, service lifecycle, default-deny execution and an explicitly authorized local build.

The GitHub Actions workflow is configured to run these checks on Linux, Windows and macOS with the .NET 10 SDK.

## 10. Maturity and exclusions

The initial implementation is an executable managed foundation, not a completed universal C# IDE or platform runtime.

Not claimed by v1:

- full semantic evaluation of arbitrary MSBuild imports and conditions;
- automatic SDK/workload installation;
- Roslyn language-server parity or integrated debugger;
- production WPF, WinUI, MAUI, Avalonia or Uno renderers;
- ORM migrations or database provider execution;
- live Orleans cluster orchestration;
- NativeAOT ABI exports;
- operating-system sandbox implementation;
- distributed atomic transactions or durable crash-safe graph storage;
- complete feature parity with all versions of the ten catalogued frameworks.

Each future capability requires a concrete owner, versioned contract, positive/negative/boundary tests and target-specific evidence.
