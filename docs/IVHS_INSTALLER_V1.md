# IVHS-Installer v1 — architecture and operating contract

## Purpose

IVHS-Installer is the shared distribution entry point for desktop applications published by Ivan-VHS. It discovers compatible release assets, downloads them, checks publisher-provided SHA-256 digests when present, and installs portable archives into a per-user directory. The product catalog is data-driven and can grow without changing the installer core.

The first catalog contains Reaper Studio, Pytyliki Workbench, OPlague Workbench, VentuSample, DAK Native Desktop, Kaskad Workbench, Ynifed Workbench and MEMENTO Desktop. It includes published application surfaces, not every library, language module, research document or repository tool.

## Platform contract

The installer detects the current OS and CPU architecture independently. v1 has explicit naming aliases for Windows, Linux and macOS, plus a generic portable-archive path for other Python-supported host OS names and machine architectures. A release asset is eligible only when its filename explicitly identifies both OS and architecture (or marks the architecture as universal). An arbitrary `app.zip` is never assumed to be portable. The generic path does not make a Windows-only executable portable; each project must publish a build for the exact host.

A project becomes installable on a platform only after its GitHub Release publishes a supported portable archive for that platform. v1 supports ZIP and tar archives. Native package formats such as MSI, PKG, DMG, DEB and RPM are intentionally not executed or installed in this first pass; they need dedicated, reviewed OS package-manager adapters.

DAK is not treated as a Linux alias. Its native host adapter can be added after DAK exposes a stable userspace, filesystem, process and package-install contract. The portable-archive path can work on a future DAK userspace only when that runtime can execute the IVHS-Installer host program and the app release publishes a DAK-compatible archive.

## Catalog and release selection

`ivhs_installer/catalog.json` is the explicit allowlist. Each product points to an `Ivan-VHS/<repo>` repository; arbitrary repository or download URLs are rejected. Stable releases are preferred. Pre-releases are opt-in with `--include-prereleases`. Drafts are always ignored. If a newer release lacks a compatible asset, the newest older compatible release can be selected and the fallback is shown.

## Integrity and extraction

- GitHub API assets are retrieved over HTTPS from GitHub-controlled hosts only.
- Publisher SHA-256 digests are verified when GitHub provides them. `--require-checksum` makes that requirement strict.
- When the publisher does not provide a digest, v1 computes and records a local SHA-256 but clearly reports that publisher verification was unavailable.
- Downloads, expanded byte counts and archive entry counts are bounded.
- Absolute paths, `..` traversal, symlinks, hard links and special files are rejected during extraction.
- Archives are extracted into a staging directory and moved into the versioned install location only after extraction succeeds.
- Package scripts and application binaries are never run by the installer.

## Install locations

- Windows: `%LOCALAPPDATA%/Programs/IVHS`
- macOS: `~/Applications/IVHS`
- Linux: `~/.local/opt/ivhs`

Each product and release tag has its own versioned directory. Existing versions are preserved; installation does not silently overwrite them.

## Optional app manifest

A release archive may include an `ivhs-app.json` at its root:

```json
{
  "schema_version": 1,
  "product_id": "reaper-studio",
  "entrypoints": {
    "windows": "Reaper-Studio.exe",
    "linux": "Reaper-Studio",
    "macos": "Reaper-Studio.app"
  }
}
```

The installer validates that the current-host entrypoint exists and records it in `IVHS-INSTALL.json`. It does not launch it. Archives without this optional manifest are still installed as portable application payloads.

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

This is the first usable package/install core, not a claim that every catalog app already publishes a build for every platform. The installer dynamically detects actual release assets and reports unsupported combinations instead of installing a mismatched binary. Releasing true cross-platform coverage also requires each application repository to publish Windows, Linux and macOS assets and preferably GitHub SHA-256 digests. The standalone installer itself is built for Windows, Linux and macOS by `.github/workflows/ivhs-installer.yml` on version tags. Other Python-supported OS targets can run from source once Python 3.10+ is available; standalone binaries for those hosts still need dedicated CI runners/build jobs.
