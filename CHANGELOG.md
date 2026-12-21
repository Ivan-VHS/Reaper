# Changelog

Notable changes to Reaper are recorded here. This file records delivered behavior and compatibility changes, not plans. Release versions follow Semantic Versioning; entries follow Keep a Changelog.

## [Unreleased]

- Added the local knowledge graph, project-specific learning paths, glossary and offline knowledge CLI; the repository-completeness workflow now validates these contracts.

### Added
- MEMENTO 1.0.0: local-first living stickers, SQLite/WAL store, PWA shell, lifecycle transitions, linked dependencies, recurring cycles, history and authenticated HTTPS LAN mode.

### Changed
- No compatibility changes to the Reaper language or runtime contracts.

### Fixed
- Updated stale top-level CLife re-exports to match the current checkpoint/recovery module, removing an import-time package failure that blocked Reaper CLI and package consumers.

### Security
- Portfolio discovery reads bounded local JSON manifests only; it does not execute inspected project code, make network calls, or collect telemetry. The HTTP service refuses non-loopback bind addresses.
