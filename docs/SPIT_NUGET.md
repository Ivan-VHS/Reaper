# .SPIT NuGet distribution

.SPIT 0.2.0 is split into three packages so the dependency-heavy Roslyn capability remains optional:

| Package | Purpose | Install |
|---|---|---|
| `Reaper.SPIT` | Core C# API: Project Compass, Impact Radar, Atomic State Weave and runtime contracts | `dotnet add package Reaper.SPIT --version 0.2.0` |
| `Reaper.SPIT.Roslyn` | Optional Roslyn source-level public API snapshots and compatibility analysis | `dotnet add package Reaper.SPIT.Roslyn --version 0.2.0` |
| `Reaper.SPIT.Tool` | Cross-platform .NET global tool; installs the `spit` command | `dotnet tool install --global Reaper.SPIT.Tool --version 0.2.0` |

All three target .NET 10 and use the repository's Apache-2.0 license. The Roslyn extension depends on the core package and Microsoft.CodeAnalysis.CSharp 5.13.0. Core-only consumers do not load Roslyn.

## Build packages locally

From the repository root:

```sh
dotnet pack polyglot/csharp/spit/Reaper.SPIT.csproj --configuration Release --output ./artifacts
dotnet pack polyglot/csharp/spit-roslyn/Reaper.SPIT.Roslyn.csproj --configuration Release --output ./artifacts
dotnet pack polyglot/csharp/spit-cli/Reaper.SPIT.Cli.csproj --configuration Release --output ./artifacts
```

The CLI depends on the core and Roslyn extension packages; implementation code is not copied into the tool package.

To test the global tool before publication:

```sh
dotnet tool install --global Reaper.SPIT.Tool --version 0.2.0 --add-source ./artifacts
spit --help
spit doctor .
```

## Publish to nuget.org

Publishing is deliberately release-tagged rather than triggered by every branch push.

1. Confirm the three package IDs are available and create a NuGet.org API key scoped to push them.
2. Add the key to the GitHub repository as an Actions secret named `NUGET_API_KEY`.
3. Merge the reviewed SPIT changes into `main` and wait for the .NET 10 build, smoke, package and local-tool installation jobs to pass.
4. Create and push a version tag from the reviewed commit:

```sh
git tag spit-v0.2.0
git push origin spit-v0.2.0
```

The `.github/workflows/spit-nuget-publish.yml` workflow validates the tag, packs all three projects with the same version, verifies each package file and pushes them to `https://api.nuget.org/v3/index.json`. It uses `--skip-duplicate` for safe retries of already accepted package versions.

Never place a NuGet API key in source control, workflow text, package metadata or command output. The workflow reads it only from the GitHub Actions secret.

## Release boundaries

A tag push can publish packages only after the publishing secret is configured and the tag points to the intended reviewed commit. The repository branch prepares packaging and automation; it does not create a NuGet.org account, reserve package IDs, create the secret, or publish a package by itself. NuGet.org controls package ID availability and final acceptance.
