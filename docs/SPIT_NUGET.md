# .SPIT NuGet distribution

This repository produces two NuGet packages:

| Package | Purpose | Install |
|---|---|---|
| `Reaper.SPIT` | C# library API | `dotnet add package Reaper.SPIT --version 0.1.0` |
| `Reaper.SPIT.Tool` | .NET global CLI tool; installs the `spit` command | `dotnet tool install --global Reaper.SPIT.Tool --version 0.1.0` |

Both target `.NET 10` and use the repository's Apache-2.0 license.

## Build packages locally

From the repository root:

```sh
dotnet pack polyglot/csharp/spit/Reaper.SPIT.csproj --configuration Release --output ./artifacts
dotnet pack polyglot/csharp/spit-cli/Reaper.SPIT.Cli.csproj --configuration Release --output ./artifacts
```

The CLI package carries a package dependency on `Reaper.SPIT`; it does not duplicate the framework implementation.

To test the global tool package before publishing:

```sh
dotnet tool install --global Reaper.SPIT.Tool --version 0.1.0 --add-source ./artifacts
spit --help
spit doctor .
```

## Publish to nuget.org

Publishing is deliberately release-tagged rather than triggered by every branch push.

1. Create a NuGet.org account and a scoped API key that can push the two package IDs.
2. Add the key to the GitHub repository as an Actions secret named `NUGET_API_KEY`.
3. Merge the reviewed SPIT changes into `main` and wait for the .NET 10 packaging CI job to pass.
4. Create and push a version tag from the merged commit:

```sh
git tag spit-v0.1.0
git push origin spit-v0.1.0
```

The `.github/workflows/spit-nuget-publish.yml` workflow validates the tag, packs both projects with that version, and pushes the packages to `https://api.nuget.org/v3/index.json`. It uses `--skip-duplicate` so a retry does not fail merely because a package version was already accepted.

Never place a NuGet API key in source control, workflow text, package metadata or command output. The workflow reads it only from the GitHub Actions secret.

## Release boundaries

A tag push can publish packages only after the publishing secret is configured and the tag points to the intended reviewed commit. This repository change prepares the packaging and automation; it does not itself create a NuGet.org account, reserve package IDs, create the secret, or publish a package. NuGet.org controls final package ID availability and acceptance.
