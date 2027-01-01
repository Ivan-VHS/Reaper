## Unreleased

- Add Reaper-native lifecycle metrics, loss coefficients, nearest-rank percentiles, retry guards and correlation checks.
- Add explicit opt-in telemetry, redacted crash-report, developer-feedback, reproduction-ticket, release and project-site gates.
- Package the new Reaper operations module and test it on the reference runtime and bytecode VM.

# Changelog

Notable changes to Reaper are recorded here. This file records delivered behavior and compatibility changes, not plans. Release versions follow Semantic Versioning; entries follow Keep a Changelog.

## [Unreleased]

### Added
- Integrated the RPR File Editor into Reaper Studio: multi-document tabs, UTF-8 open/save, Reaper-aware syntax highlighting, canonical parser/type-check diagnostics, and token-preserving formatting.
- Reaper-native release lifecycle policy with Alpha/Beta/RC/GA/LTS admission gates, SemVer validation, deprecation cadence, local crash-intake rules and LTS backport evidence.
- Release specification, source-grammar notes, migration policy and an evidence-based known-issues ledger.
- Deterministic IVHS release-manifest timestamps from SOURCE_DATE_EPOCH and regression tests for repeatable manifests and archives.

### Added
- Reaper-native release lifecycle policy with Alpha/Beta/RC/GA/LTS admission gates, SemVer validation, deprecation cadence, local crash-intake rules and LTS backport evidence.
- Release lifecycle specification, source grammar, migration policy and evidence-based known-issues ledger.
- Deterministic IVHS release-manifest timestamps from SOURCE_DATE_EPOCH and regression tests for repeatable manifests.

- Added the local knowledge graph, project-specific learning paths, glossary and offline knowledge CLI; the repository-completeness workflow now validates these contracts.

### Added
- MEMENTO 1.0.0: local-first living stickers, SQLite/WAL store, PWA shell, lifecycle transitions, linked dependencies, recurring cycles, history and authenticated HTTPS LAN mode.

### Changed
- No compatibility changes to the Reaper language or runtime contracts.

### Fixed
- Updated stale top-level CLife re-exports to match the current checkpoint/recovery module, removing an import-time package failure that blocked Reaper CLI and package consumers.

### Security
- Portfolio discovery reads bounded local JSON manifests only; it does not execute inspected project code, make network calls, or collect telemetry. The HTTP service refuses non-loopback bind addresses.
