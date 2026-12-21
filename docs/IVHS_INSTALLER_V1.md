# IVHS-Installer v1 — architecture and operating contract

## Purpose

IVHS-Installer is the shared distribution entry point for desktop applications published by Ivan-VHS. It discovers compatible release assets, downloads them, checks publisher-provided SHA-256 digests when present, and installs portable archives into a per-user directory. The product catalog is data-driven and can grow without changing the installer core.

The first catalog contains Reaper Studio, Pytyliki Workbench, OPlague Workbench, VentuSample, DAK Native Desktop, Kaskad Workbench, Ynifed Workbench and MEMENTO Desktop. It includes published application surfaces, not every library, language module, research document or repository tool.

## Platform contract

The installer detects the current OS and CPU architecture independently. v1 has explicit naming aliases for Windows, Linux and macOS, plus a generic portable-archive path for other Python-supported host OS names and machine architectures. A release asset is eligible only when its filename explicitly identifies both OS and architecture (or marks the architecture as universal). An arbitrary `app.zip` is never assumed to be portable. The generic path does not make a Windows-only executable portable; each project must publish a build for the exact host.

A project becomes installable on a platform only after its GitHub Release publishes a supported portable archive for that platform. IVHS v1 uses one canonical ZIP name: `ivhs-<product-id>-<platform-id>.zip`. Platform IDs are `windows-x64`, `linux-x64`, `macos-x64` and `macos-arm64`. The same archive contract applies to all eight catalog products.

The release publication contract is documented in [IVHS_RELEASE_CONTRACT_V1.md](IVHS_RELEASE_CONTRACT_V1.md) and the manifest schema is in [ivhs.application-release.v1.schema.json](../schemas/ivhs.application-release.v1.schema.json). Each archive must contain `ivhs-app.json` identifying publisher, product, version, source commit, operating system, CPU architecture and entrypoint. The GitHub Release also attaches `IVHS-RELEASE-MANIFEST.json` and `SHA256SUMS.txt`. Standard IVHS assets are rejected when their application manifest is absent, mismatched or targeted at a different OS/architecture. Legacy non-IVHS archive names remain supported during migration.

Native package formats such as MSI, PKG, DMG, DEB and RPM are intentionally not executed or installed in this first pass; they need dedicated, reviewed OS package-manager adapters.

DAK is not treated as a Linux alias. Its native host adapter can be added after DAK exposes a stable userspace, filesystem, process and package-install contract. The portable-archive path can work on a future DAK userspace only when that runtime can execute the IVHS-Installer host program and the app release publishes a DAK-compatible archive.

## Catalog and release selection

`ivhs_installer/catalog.json` is the explicit allowlist. Each product points to an `Ivan-VHS/<repo>` repository; arbitrary repository or download URLs are rejected. Stable releases are preferred. Pre-releases are opt-in with `--include-prereleases`. Drafts are always ignored. If a newer release lacks a compatible asset, the newest older compatible release can be selected and the fallback is shown.

## Integrity and extraction

- GitHub API assets are retrieved over HTTPS from GitHub-controlled hosts only.
- The GitHub Release API asset digest is checked first when available.
- If the API omits the archive digest, IVHS-Installer downloads `SHA256SUMS.txt` and verifies the exact archive entry. If both signals exist, they must agree.
- `--require-checksum` refuses installation unless one of those publisher-provided SHA-256 signals verifies the archive.
- If neither publisher signal is available and strict mode is off, v1 computes and records a local SHA-256 while clearly reporting that publisher verification was unavailable.
- Downloads, expanded byte counts and archive entry counts are bounded.
- Absolute paths, `..` traversal, symlinks, hard links and special files are rejected during extraction.
- Archives are extracted into a staging directory and moved into the versioned install location only after extraction succeeds.
- Package scripts and application binaries are never run by the installer.

## Install locations

- Windows: `%LOCALAPPDATA%/Programs/IVHS`
- macOS: `~/Applications/IVHS`
- Linux: `~/.local/opt/ivhs`

Each product and release tag has its own versioned directory. Existing versions are preserved; installation does not silently overwrite them.

## Application manifest

Every standard IVHS archive must contain an `ivhs-app.json` at its root. A Windows x64 package has this shape:

```json
{
  "schema": "ivhs.application-release",
  "schema_version": 1,
  "publisher": "Ivan-VHS",
  "product_id": "reaper-studio",
  "product_name": "Reaper Studio",
  "version": "v1.2.3",
  "repository": "Ivan-VHS/Reaper",
  "source": {"ref": "v1.2.3", "commit": "<40-character source commit>"},
  "platform": {"os": "windows", "architecture": "x86_64", "id": "windows-x64"},
  "entrypoints": {"windows": "Reaper-Studio.exe"}
}
```

The installer validates the schema marker, publisher, product ID, repository, release tag, OS, architecture and declared entrypoint before moving the staged payload into its versioned installation directory. It records the validated entrypoint in `IVHS-INSTALL.json`; it does not execute it. Legacy archives without the IVHS filename prefix remain installable under the older, less strict compatibility path.

## CLI

```sh
ivhs-installer platform
ivhs-installer catalog
ivhs-installer list
ivhs-installer list --include-prereleases
ivhs-installer install reaper-studio
ivhs-installer install-all
ivhs-installer install-all --dry-run
ivhs-installer install-all --include-prereleases --require-checksum
```

`GH_TOKEN` or `GITHUB_TOKEN` may be set to avoid unauthenticated GitHub API rate limits. `--install-root` overrides the per-user target directory.

## Maturity and current limits

This integration standardizes publication for the eight catalog applications. The release workflow changes are being proposed in one PR per application; they do not rewrite existing published releases. At this stage the product workflows package Windows x64 desktop applications. DAK's existing Linux job produces a validated executable but not a complete deployed runtime archive, so it is not exposed as an installable Linux release. No macOS target is claimed yet. Each repository can add `linux-x64`, `macos-x64` or `macos-arm64` by building, bundling, smoke-testing and publishing that exact target with the same helper. IVHS-Installer automatically exposes only the assets actually published for the detected host.

The installer executable itself is built for Windows, Linux and macOS by `.github/workflows/ivhs-installer.yml` on version tags. Other Python-supported OS targets can run the source package once Python 3.10+ is available; standalone binaries for those hosts still need dedicated CI runners/build jobs.
