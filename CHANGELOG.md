## Unreleased

- Add Reaper-native lifecycle metrics, loss coefficients, nearest-rank percentiles, retry guards and correlation checks.
- Add explicit opt-in telemetry, redacted crash-report, developer-feedback, reproduction-ticket, release and project-site gates.
- Package the new Reaper operations module and test it on the reference runtime and bytecode VM.

# Changelog

Notable changes to Reaper are recorded here. This file records delivered behavior and compatibility changes, not plans. Release versions follow Semantic Versioning; entries follow Keep a Changelog.

## [Unreleased]

- Added the local knowledge graph, project-specific learning paths, glossary and offline knowledge CLI; the repository-completeness workflow now validates these contracts.

### Added
- Offline-first Reaper package tooling v1: strict source manifests, local dependency resolution, deterministic lockfiles, reproducible `.rpk` bundles and atomic content-addressed cache installation.
- Shared C17/Python package-tree SHA-256 contract with native and Python regression tests.

### Changed
- No compatibility changes to the Reaper language or runtime contracts.

### Fixed
- Updated stale top-level CLife re-exports to match the current checkpoint/recovery module, removing an import-time package failure that blocked Reaper CLI and package consumers.

### Security
- Portfolio discovery reads bounded local JSON manifests only; it does not execute inspected project code, make network calls, or collect telemetry. The HTTP service refuses non-loopback bind addresses.
