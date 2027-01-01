# Reaper syntax highlighting — MORA semantic distribution

**Canonical design system:** MORA  
**Themes:** MORA Light / MORA Dark  
**Language file ownership:** the existing VS Code `most` ID continues to own both `.rpr` and `.most`.  
**Grammar source of truth:** the implemented Reaper lexical and syntax contract, not the reserved token catalogue.

## Semantic color roles

| Role | Meaning | Presentation |
|---|---|---|
| Declaration | Implemented `make`, `vary`, `change`, `craft`, `reg` and `scenario` | Structural accent |
| Control | Implemented control/expression words, including `continue` | High-visibility control tone |
| Import | `import`, `export`, `as` | Warm contextual tone |
| Constants | `true`, `false`, `nothing` and localized spellings | Green/cyan family |
| Types | Primitive names and names in typed-signature positions | Cyan |
| Function | Function declarations and call sites | Warm copper |
| Builtin | Registered runtime functions that are not reserved grammar words | Golden amber |
| String / escape | String contents, valid escapes, invalid escapes | Green / violet / explicit error |
| Number | Numeric literals | Amber |
| Operator / pipeline | Operators and `::` separately | Rose / blue-cyan |
| Punctuation | Delimiters and separators | Neutral alloy |
| Comment | `#` line comments | Muted alloy |
| Reserved | Catalogued words without an implemented parser production | Muted, italicized; not styled as executable syntax |
| Identifier / parameter / property | Ordinary names, function parameters and property names | Neutral, sand and green-gray |

The typed-signature milestone is partial: type names are colored when the scanner sees signature annotation positions, while the highlighter remains a presentation layer rather than a full type checker. The theme classifies tokens for presentation only. It does not authorize new syntax or turn reserved catalogue entries into parser productions. The Reaper `.rpr` lexical comment marker is `#`; legacy generic-language highlighting remains separate.

## VS Code

Open `editors/vscode` as an Extension Development Host folder, or package it with the VS Code extension tooling.

1. Open the folder in VS Code and press F5 to launch an Extension Development Host.
2. Open a `.rpr` or `.most` file.
3. Run **Preferences: Color Theme** and choose **MORA Dark** or **MORA Light**.

The existing language ID and extensions are unchanged. The pre-existing MOST light theme remains registered. The themes provide editor chrome and semantic TextMate token colors, including terminal ANSI roles.

## Browser: GitHub and Gists

The Manifest V3 adapter is in `editors/browser`. Its current manifest is intentionally limited to GitHub and Gist pages. For Chromium-based browsers, enable Developer Mode on the extensions page and choose **Load unpacked**. For Firefox, use `about:debugging#/runtime/this-firefox` and **Load Temporary Add-on**.

The script only restyles HTML code blocks and source-view elements in the current page. It does not upload code or execute snippets. It cannot recolor arbitrary websites, native windows, terminal emulators, PDF canvases, screenshots, image-only code or inaccessible cross-origin frames.

## Pygments terminal adapter

The optional terminal adapter is in `editors/pygments`. Install Pygments in the highlighting environment, then run:

```sh
python editors/pygments/highlight_reaper.py path/to/example.rpr --theme dark
python editors/pygments/highlight_reaper.py path/to/example.rpr --theme light
```

The formatter emits ANSI terminal colors. Terminal palette fidelity depends on the receiving terminal's color capability.

## Sublime Text, TextMate and Vim

- Sublime Text: open a `.rpr` or `.most` file with `editors/sublime/Reaper.sublime-syntax`.
- TextMate-compatible editors: install `editors/textmate/Reaper.tmLanguage.json` for `.rpr` / `.most` and load `editors/textmate/Reaper-MORA-Dark.tmTheme` as a color theme.
- Vim/Neovim: add `editors/vim` to the runtime path, enable filetype detection, then select `reaper-mora-dark` as colorscheme.

## Native Reaper Studio

The native editor uses the `highlight_spans` semantic role output and `syntax_palette_for()` from `reaper.ui_theme`. Theme mode and persona accent are independent. The accent is selectable in **View → Акцентное семейство MORA** (MORA base, Cable, Jack Harper / Призрак, Ging Freecss, Shanks) and persists beside the theme choice in the Studio UI settings. `MORA_UI_ACCENT=cable|harper|ging|shanks|mora` can override the saved choice for managed deployments; the default is `harper`. Syntax role colors follow light/dark/high-contrast mode and do not rewrite source, parser or language-service semantics.

## Platform boundaries

There is no universal repository-level mechanism for forcing arbitrary third-party native applications to use MORA. Each supported application consumes its own theme, grammar, plugin or host-native adapter. OS-wide appearance injection, browser-store publishing, signed packages, runtime visual regression on each operating system and third-party application integrations are separate release work. The adapters in this repository are source integrations; their checked-in presence is not evidence of marketplace publication or runtime testing on every target host.
