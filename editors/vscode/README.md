# Reaper language support for Visual Studio Code

This folder provides TextMate syntax support and language registration for Reaper source and its related surface profiles.

## Language identifiers

| VS Code ID | File extensions | Purpose |
|---|---|---|
| `reaper` | `.rpr`, `.rpr2` | Canonical Reaper and opt-in expressive-v2 source |
| `most` | `.most` | Russian МОСТ surface profile sharing Reaper semantics |
| `ka` | `.ka` | Ukrainian KA surface profile sharing Reaper semantics |
| `genreflow` | `.gen` | Separate GENREFLOW domain format |

`.rpr` and `.rpr2` are registered under the stable `reaper` language ID. `.most` and `.ka` keep separate editor identifiers because they select localized keyword surfaces; they are not separate language runtimes.

Each language ID has a matching TextMate grammar and scope. Reaper comments use `#`; the MOST grammar follows the same source comment convention.

## Capabilities and boundaries

Syntax highlighting and editor registration do not execute source code and do not provide semantic analysis. The extension package does not claim an activated VS Code LSP or DAP client. Reaper's separately available services remain documented in the main language repository.

## GitHub Linguist

VS Code/TextMate support is independent from GitHub.com language-bar recognition. The upstream Linguist contribution is not yet accepted. Current usage evidence, maintainer thresholds, and the exact upstream submission gate are documented in [GitHub Linguist readiness](../../docs/GITHUB_LINGUIST_READINESS.md). Do not claim that GitHub already classifies `.rpr` as Reaper.

## References

- [Reaper language canon](../../docs/LANGUAGE_CANON.md)
- [Implemented grammar profile](../../docs/REAPER_LANGUAGE_GRAMMAR_V1.md)
- [GitHub Linguist readiness](../../docs/GITHUB_LINGUIST_READINESS.md)
- [Main Reaper README](../../README.md)
