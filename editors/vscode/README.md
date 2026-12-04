<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="../../assets/readme/hero-banner-dark.svg"><source media="(prefers-color-scheme: light)" srcset="../../assets/readme/hero-banner-light.svg"><img src="../../assets/readme/hero-banner-light.svg" alt="Reaper language tooling" width="720"></picture></p>

# Reaper syntax support for Visual Studio Code

This folder contains syntax-only VS Code language support for `.rpr`, `.most` and `.gen` files: language registration, bracket matching, comments, strings, indentation and TextMate syntax grammars. Reaper uses the shared `source.reaper` scope and the MORA Dark / MORA Light themes.

GENREFLOW uses its own `genreflow` language ID, `.gen` extension and genre-aware TextMate grammar. The existing Reaper/MOST registration continues to own `.rpr`.

[MORA visual system](../../design-system/mora/README.md) · [Reaper semantic syntax guide](../../docs/REAPER_MORA_SYNTAX.md) · [Reaper README](../../README.md) · [Studio and IDE contract](../../docs/REAPER_IDE.md) · [Feature and maturity matrix](../../docs/FEATURES.md) · [GENREFLOW domain](../../domains/genreflow/README.md)

## GENREFLOW source support

The GENREFLOW contribution highlights genre declarations, composition sections, timing and acoustic units, musical roles, mode names, seeds and flow operators. It is editor presentation only. The C17 bootstrap compiler and Reaper domain contract live under `domains/genreflow/`; this grammar does not claim semantic completion, live diagnostics or MIDI generation inside VS Code.

## MORA editor themes

Choose **MORA Dark** or **MORA Light** from **Preferences: Color Theme**. Both use the same Reaper semantic scopes and editor chrome palette. The existing MOST White Red Blue theme remains available. The `.rpr` and `.most` extensions remain registered to the existing `most` language ID for compatibility.

## Install and develop

Open this directory as an extension-development folder in VS Code. Review the checked-in `package.json` and grammar configuration before packaging. No Marketplace publication is claimed.

## Feature boundary

| Surface | Available here | Not included here |
|---|---|---|
| Language registration | `.rpr`, `.most`, `.gen` | Runtime execution |
| Syntax presentation | Comments, strings, brackets, indentation and TextMate grammar | Semantic AST or project-wide type analysis |
| Runtime language tools | Separate Reaper stdio services | Automatically activated extension client |

## Related Reaper services

The main Reaper package exposes local stdio services:

- `reaper-lsp` — document-local diagnostics, completion, hover, symbols, lexical navigation and formatting in the implemented subset.
- `reaper-dap` — the implemented line-breakpoint and statement-step subset.

These services are not packaged as a VS Code client in this folder and are not activated automatically by this syntax package. Do not claim cross-file type inference, AST refactoring, conditional breakpoints, expression evaluation, profiling or full native C17 parity.

## Security and accessibility

Syntax highlighting grants no runtime, hardware or driver permissions. Keep grammar rules aligned with the canonical language contract, preserve keyboard and theme accessibility, and do not execute project files as part of syntax presentation.

**Maintainer rule:** source, extension manifest and tests define the actual extension surface. Roadmap entries do not expand it.
