# SPIT API Radar v1

**Package:** `Reaper.SPIT.Roslyn`  
**Namespace:** `Reaper.SPIT.Roslyn`  
**Framework:** .NET 10 / C# 14  
**Snapshot format:** `ivhs.spit-api-snapshot.v1`

## Purpose

API Radar provides a reviewed source-level baseline for the public C# surface of a project. It helps teams answer whether a change removed or altered a public declaration before they merge or publish a library.

It is an optional Roslyn extension. The core `Reaper.SPIT` package remains free of Roslyn dependencies.

## Capture and compare

Use the API from C#:

```csharp
using Reaper.SPIT.Roslyn;

var snapshot = SpitApiRadar.AnalyzeProject("src/Library/Library.csproj");
File.WriteAllText("api-baseline.spit-api.json", snapshot.ToJson());

var baseline = SpitApiSnapshot.Read("api-baseline.spit-api.json");
var current = SpitApiRadar.AnalyzeProject("src/Library/Library.csproj");
var comparison = SpitApiRadar.Compare(baseline, current);

Console.WriteLine(comparison.ToMarkdown());
```

Or use the global CLI:

```sh
spit api snapshot src/Library/Library.csproj --out api-baseline.spit-api.json
spit api compare api-baseline.spit-api.json src/Library/Library.csproj
```

The baseline is a review artifact. Commit it to the repository or store it in the release pipeline with the corresponding source revision. A digest detects accidental or unreviewed snapshot modification; it is not a digital signature or proof of publisher identity.

## Member coverage

The v1 scanner captures source-visible public and protected:

- classes, structs, interfaces, records and enums;
- delegates;
- methods and constructors;
- properties and indexers;
- fields and events;
- enum members and their declared values.

Method and accessor bodies are removed before signature comparison. Parameter types, modifiers, generic arity, return/property types, constraints and default values remain in the declaration text. Type and member identities are deterministically ordered.

Breaking-change rules:

| Code | Meaning | Classification |
|---|---|---|
| `SPIT-API-B1001` | Public member was removed | Breaking |
| `SPIT-API-B1002` | Existing public member signature changed | Breaking |
| `SPIT-API-B1003` | New abstract interface/base contract member | Potentially breaking |
| `SPIT-API-I1003` | New ordinary public member | Informational |
| `SPIT-API-E1001` | C# syntax error | Incomplete analysis |
| `SPIT-API-E1002` | Conflicting declarations share an API identity | Incomplete analysis |
| `SPIT-API-W0001` | Conditional compilation was found | Incomplete analysis |
| `SPIT-API-W0002` | Symbolic-link entry was skipped | Incomplete analysis |

## Determinism and resource limits

The scanner:

- orders source paths and API identities ordinally;
- hashes source inputs and a canonical snapshot representation with SHA-256;
- reads source as strict UTF-8;
- caps a scan at 5,000 source files and 20,000 visited entries;
- caps each source file at 2 MiB and total source bytes at 64 MiB;
- skips VCS/build output and symbolic links;
- rejects a symbolic-link project root and baseline file;
- never calls MSBuild, restores packages, runs dotnet, executes source code or writes into the inspected project.

The CLI writes snapshots only to the explicit `--out` destination, using a same-directory temporary file and atomic replacement.

## Compatibility gate semantics

`SpitApiComparison.IsComplete` is false when either snapshot is incomplete or target framework lists differ. Such a comparison cannot prove compatibility and should fail a strict release gate.

CLI exit codes:

- `0`: complete comparison with no breaking differences;
- `1`: incomplete analysis; compatibility is unknown;
- `3`: complete comparison found breaking changes;
- `2`: command failed;
- `64`: invalid command usage.

## Deliberate limits

API Radar v1 is a syntax-level contract comparison, not a semantic compiler or binary compatibility analyzer. In particular, it does not:

- evaluate MSBuild imports, conditions, property functions, project compile-item selection or solution configuration;
- calculate target-specific preprocessor symbols; any conditional-compilation directive marks the snapshot incomplete;
- include generated files under ignored build directories;
- inspect referenced assembly metadata or runtime binding behavior;
- model compiler-synthesized members and all language-generated APIs;
- prove binary, behavioral or source compatibility for every downstream consumer.

The tool is intentionally conservative about incomplete scans. Do not treat a clean syntax comparison as a full SemVer guarantee. Use a compiler-based compatibility analyzer and downstream build/test matrix where stronger evidence is required.
