<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="../../assets/readme/hero-banner-dark.svg"><source media="(prefers-color-scheme: light)" srcset="../../assets/readme/hero-banner-light.svg"><img src="../../assets/readme/hero-banner-light.svg" alt="Reaper language tooling" width="720"></picture></p>


## 🧸 Kids’ Corner

**What is this?** This folder adds syntax colouring and editing support for Reaper files in VS Code. It helps you read program text.

**How do I use it?** Open the extension folder and inspect its settings first. Use Reaper’s separate tools to check or run a program.

**Remember:** Colouring does not run a program or prove that it is correct. It only makes the text easier to read.

**Little dictionary:** syntax = writing rules; highlighting = helpful colours; compiler = a separate checking tool.


This directory contains syntax-only VS Code language support for `.most`, `.rpr` and `.gen` files: language registration, bracket matching, comments, strings, indentation and TextMate syntax coloring. GENREFLOW uses its own `genreflow` language id, `.gen` extension and genre-aware TextMate grammar; the existing Reaper/MOST registration continues to own `.rpr`.

[Main Reaper README](../../README.md) · [IDE contract](../../docs/REAPER_IDE.md) · [Feature and maturity matrix](../../docs/FEATURES.md)

**Scope:** syntax-only editor presentation for `.rpr` and `.most` files. This folder registers the languages and provides bracket matching, comments, strings, indentation and TextMate syntax coloring. It does not ship a parser or runtime.

## GENREFLOW source support

The GENREFLOW contribution highlights genre declarations, composition sections, timing and acoustic units, musical roles, mode names, seeds and flow operators. It is editor presentation only. The C17 bootstrap compiler and Reaper domain contract live under `domains/genreflow/`; this grammar does not claim semantic completion, live diagnostics or MIDI generation inside VS Code.

## Related language services

Open this folder as an extension-development folder in VS Code. Review the checked-in `package.json` and grammar configuration before packaging. No Marketplace publication is claimed.

## Feature boundary

| Surface | Available here | Not included here |
|---|---|---|
| Language registration | `.rpr` and `.most` | Runtime execution |
| Syntax presentation | Comments, strings, brackets, indentation and TextMate grammar | Semantic AST or project-wide type analysis |
| Runtime language tools | Separate Reaper stdio services | Automatically activated extension client |

## Related Reaper services

The main Reaper package exposes local stdio services:

- `reaper-lsp` — document-local diagnostics, completion, hover, symbols, lexical navigation and formatting in the implemented subset.
- `reaper-dap` — the implemented line-breakpoint and statement-step subset.

These services are not packaged as a VS Code client in this folder and are not activated automatically by this syntax package. Do not claim cross-file type inference, AST refactoring, conditional breakpoints, expression evaluation, profiling or full native C17 parity.

## Security and accessibility

Syntax highlighting grants no runtime, hardware or driver permissions. Keep grammar rules aligned with the canonical language contract, preserve keyboard and theme accessibility, and do not execute project files as part of syntax presentation.

**Maintainer rule:** source, extension manifest and tests define the actual extension surface; roadmap entries do not expand it.
