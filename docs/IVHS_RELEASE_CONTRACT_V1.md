# IVHS Application Release Contract v1

Every application release managed by IVHS-Installer uses the same portable package format.

## Platform identifiers

- `windows-x64` — Windows x86_64
- `linux-x64` — Linux x86_64
- `macos-x64` — macOS Intel x86_64
- `macos-arm64` — macOS Apple Silicon

A repository publishes only targets that it builds and tests on its own CI. Missing targets remain unavailable; a package for one OS is never repackaged or relabelled as another.

## Release asset

The single application archive is named:

```
ivhs-<product-id>-<platform-id>.zip
```

The archive root must contain `ivhs-app.json`, the application files, its required runtime dependencies, and the project's README/license notices. The application manifest follows `schemas/ivhs.application-release.v1.schema.json` and binds the package to its product ID, release version, source commit, OS, CPU architecture and optional entrypoint.

The release also attaches:

- `IVHS-RELEASE-MANIFEST.json` — the index of all platform archives in that release.
- `SHA256SUMS.txt` — SHA-256 checksums of the application archives.

The GitHub Release API asset digest is used by IVHS-Installer as the primary publisher integrity signal; the sidecar checksums provide a portable verification record.

## Publication rules

1. Build on the actual target OS and architecture runner.
2. Include all non-system runtime dependencies in the portable archive; do not publish build-directory artifacts as applications.
3. Create `ivhs-app.json` with the common helper `scripts/ivhs_release.py package`.
4. Validate and aggregate archives with `scripts/ivhs_release.py finalize` before publishing.
5. Use immutable, tag-bound release artifacts. Preview releases may use the same layout and are opt-in in IVHS-Installer.
6. Never claim platform support before build, smoke test and package validation succeed.

The format does not itself promise ABI compatibility across operating systems. Native package installers (MSI, PKG, DMG, DEB, RPM) may be added as future adapters, while the ZIP package contract remains stable.
