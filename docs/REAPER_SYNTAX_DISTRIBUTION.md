# Reaper Spectrum — syntax highlighting distribution

**Language scopes:** `source.reaper`  
**Files:** `.rpr` and `.most` remain owned by the existing VS Code `most` language ID.  
**Canonical palette:** `reaper/syntax_spectrum.py` mirrored in `design-system/mora/tokens.v1.json`.  
**Status:** source adapters and regression tests are included in this branch; marketplace publication and GitHub Linguist upstream acceptance are not claimed.

## Color system

Reaper Spectrum separates language meaning from product chrome. MORA remains the editor/workbench design system; Spectrum owns all source-code role colours.

| Semantic role | Dark | Light |
|---|---|---|
| Declaration | `#C792EA` | `#70409B` |
| Control flow | `#FF9E64` | `#A94D20` |
| Function | `#82AAFF` | `#285AA5` |
| Type | `#56D6C9` | `#08766F` |
| String / escape | `#C3E88D` / `#D9A5ED` | `#426E1D` / `#744F8C` |
| Constant / number | `#FFCB6B` / `#F78C6C` | `#875C00` / `#A64D20` |
| Import / built-in | `#B4A0F5` / `#4FC1FF` | `#5B4A9E` / `#006D9E` |
| Reserved / identifier | `#B7A1C8` / `#E7EDF5` | `#73577F` / `#17212B` |
| Parameter / property | `#E3CBA5` / `#A8C8B3` | `#684C39` / `#385D50` |
| Operator / `::` | `#D6DEEB` / `#56D6C9` | `#34465D` / `#08766F` |
| Comment / invalid | `#A1ADB8` / `#FF7777` | `#596A73` / `#B42332` |

The `high_contrast` mode keeps the same role names with stronger foregrounds. The registry distinguishes executable syntax from reserved catalog words; colour never makes an unsupported grammar form executable.

## Editor integrations

### Reaper IDE and Reaper Studio

The Tk IDE uses `reaper.ide_support.highlight_spans()` plus the shared `syntax_palette_for()` adapter from `reaper.ui_theme`. It passes the active filename into the scanner, applies individual tags for each semantic role, and refreshes them after edits/theme changes. Native Win32 Studio uses the C17 lexer and the same Spectrum color family for keywords, functions, types, parameters, properties, literals, operators and comments.

### VS Code

Open `editors/vscode` as an Extension Development Host or package it using the repository's VS Code extension workflow. Open `.rpr` or `.most`, then select one of:

- **Reaper Spectrum Dark**
- **Reaper Spectrum Light**
- **Reaper Spectrum High Contrast**

The existing `most` language ID and `.rpr` / `.most` extension associations are preserved. MORA Dark and MORA Light remain available as compatible shell themes with the same syntax-token mapping.

### TextMate-compatible editors, Sublime, Vim and Neovim

- TextMate-compatible editors: `editors/textmate/Reaper.tmLanguage.json` plus the synchronized dark `.tmTheme` adapter.
- Sublime Text: `editors/sublime/Reaper.sublime-syntax`.
- Vim/Neovim: add `editors/vim` to `runtimepath`; use the `reaper-ghost-cable` compatibility colorscheme alias.

### Terminal

Install Pygments in the highlighting environment and use:

```sh
python editors/pygments/highlight_reaper.py program.rpr --theme dark
python editors/pygments/highlight_reaper.py program.rpr --theme light
```

### Browser

`editors/browser` is a local-only Manifest V3 adapter for supported GitHub/Gist code blocks. It restyles HTML text nodes only; it does not upload code or execute snippets. It cannot recolor arbitrary native applications, screenshots, PDF canvases or inaccessible cross-origin frames.

## LSP semantic tokens

`reaper/lsp.py` advertises `textDocument/semanticTokens/full`, shares the Reaper Studio role scanner, maps roles to the standard LSP legend and encodes ranges in UTF-16 code units. This is lexical/structural highlighting, not a fully resolved cross-file type stream.

## GitHub.com boundary

GitHub does not load an arbitrary `.tmLanguage.json` file from a repository as that repository's custom highlighter. A `.gitattributes` override can select a language Linguist already knows; it cannot independently publish a new grammar to GitHub.com.

The local grammar and browser adapter provide usable highlighting in supported clients. Native GitHub `.rpr` highlighting still requires a separate upstream contribution to `github-linguist/linguist` (language definition, sample, grammar mapping and tests), acceptance and deployment. Until then, repository presence is not evidence of GitHub.com native syntax-color support.

## Semantic boundary

Reaper Spectrum is a presentation layer. It does not parse, type-check, execute code, grant capabilities or add syntax. PascalCase custom types and some context-sensitive binding roles are lexical heuristics until the compiler publishes resolved symbols for editor consumption.

