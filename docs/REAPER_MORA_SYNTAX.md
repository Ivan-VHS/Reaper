# Reaper Spectrum — unified Reaper syntax highlighting

**Canonical syntax palette:** Reaper Spectrum (`reaper.syntax-spectrum.v1`)  
**Product chrome:** MORA  
**Syntax themes:** Reaper Spectrum Dark / Light / High Contrast  
**Compatible shell themes:** MORA Light / MORA Dark  
**Language file ownership:** the existing VS Code `most` ID continues to own both `.rpr` and `.most`.  
**Grammar source of truth:** the implemented Reaper lexical and syntax contract, not the reserved token catalogue.

## Semantic color roles

| Role | Meaning | Presentation |
|---|---|---|
| Declaration | Implemented `make`, `vary`, `change`, `craft`, `reg` and `scenario` | Violet `#C792EA` |
| Control | Implemented control/expression words, including `continue` | Orange `#FF9E64` |
| Import | `import`, `export`, `as` | Lavender `#B4A0F5` |
| Constants | `true`, `false`, `nothing`, uppercase constants | Gold `#FFCB6B` |
| Types | Primitive names and PascalCase/typed-signature names | Teal `#56D6C9` |
| Function | Function declarations and call sites | Blue `#82AAFF` |
| Builtin | Registered runtime functions that are not reserved grammar words | Sky `#4FC1FF` |
| String / escape | String contents, valid escapes, invalid escapes | Green `#C3E88D` / violet `#D9A5ED` / red `#FF7777` |
| Number | Numeric literals | Coral `#F78C6C` |
| Operator / pipeline | Operators and `::` separately | Pale neutral `#D6DEEB` / teal `#56D6C9` |
| Punctuation | Delimiters and separators | Alloy `#AEB9C5` |
| Comment | `#` line comments | Muted `#A1ADB8` |
| Reserved | Catalogued words without an implemented parser production | Muted, italicized; not styled as executable syntax |
| Identifier / parameter / property | Ordinary names, function parameters and property names | White `#E7EDF5`, sand `#E3CBA5`, sage `#A8C8B3` |

The editor scanner recognizes declarations, binding names, parameters, property names, known built-ins, literals and type-like names for presentation. PascalCase custom types and some binding roles remain lexical heuristics, not a compiler-owned scope/type resolution pass. The LSP semantic-token response uses the same role classifier and UTF-16 source coordinates; it does not claim cross-file type inference. The theme classifies tokens for presentation only. It does not authorize new syntax or turn reserved catalogue entries into parser productions. The Reaper `.rpr` lexical comment marker is `#`; legacy generic-language highlighting remains separate.


## Canonical palettes

All adapters consume the same stable role names from `reaper/syntax_spectrum.py` and `design-system/mora/tokens.v1.json`. MORA owns editor chrome; Reaper Spectrum owns source-code colours. Changing a shell accent never recolours syntax.

| Role | Dark | Light |
|---|---|---|
| Declaration | `#C792EA` | `#70409B` |
| Control flow | `#FF9E64` | `#A94D20` |
| Function | `#82AAFF` | `#285AA5` |
| Type | `#56D6C9` | `#08766F` |
| String | `#C3E88D` | `#426E1D` |
| Constant | `#FFCB6B` | `#875C00` |
| Number | `#F78C6C` | `#A64D20` |
| Import | `#B4A0F5` | `#5B4A9E` |
| Built-in | `#4FC1FF` | `#006D9E` |
| Reserved | `#B7A1C8` | `#73577F` |
| Operator / `::` | `#D6DEEB` / `#56D6C9` | `#34465D` / `#08766F` |
| Identifier | `#E7EDF5` | `#17212B` |
| Parameter / property | `#E3CBA5` / `#A8C8B3` | `#684C39` / `#385D50` |
| Comment | `#A1ADB8` | `#596A73` |

`high_contrast` is a separate palette in the token source and preserves the same role keys. Invalid strings/escapes use an explicit error treatment; diagnostics remain a separate status channel.
## VS Code

Open `editors/vscode` as an Extension Development Host folder, or package it with the VS Code extension tooling.

1. Open the folder in VS Code and press F5 to launch an Extension Development Host.
2. Open a `.rpr` or `.most` file.
3. Run **Preferences: Color Theme** and choose **Reaper Spectrum Dark**, **Reaper Spectrum Light** or **Reaper Spectrum High Contrast**. MORA Dark and MORA Light remain as compatible shell-theme variants.

The existing language ID and extensions are unchanged. The pre-existing MOST light theme remains registered. The Spectrum themes provide the canonical semantic token colors; shell UI colors remain independent.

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
- TextMate-compatible editors: install `editors/textmate/Reaper.tmLanguage.json` for `.rpr` / `.most` and load the synchronized `editors/textmate/Reaper-Ghost-Cable.tmTheme` compatibility file as a color theme.
- Vim/Neovim: add `editors/vim` to the runtime path, enable filetype detection, then select `reaper-mora-dark` as colorscheme.

## Native Reaper Studio

The native Tk editor uses the shared `highlight_spans` roles and `syntax_palette_for()` from `reaper.ui_theme`. Native Win32 Studio applies the same role family through its C17 lexer adapter. The Reaper LSP also advertises `textDocument/semanticTokens/full` with UTF-16 positions. Theme mode and persona accent are independent. The accent is selectable in **View → Акцентное семейство MORA** (MORA base, Cable, Jack Harper / Призрак, Ging Freecss, Shanks) and persists beside the theme choice in the Studio UI settings. `MORA_UI_ACCENT=cable|harper|ging|shanks|mora` can override the saved choice for managed deployments; the default is `harper`. Syntax role colors follow light/dark/high-contrast mode and do not rewrite source, parser or language-service semantics.

## Platform boundaries

There is no universal repository-level mechanism for forcing arbitrary third-party native applications to use MORA. Each supported application consumes its own theme, grammar, plugin or host-native adapter. OS-wide appearance injection, browser-store publishing, signed packages, runtime visual regression on each operating system and third-party application integrations are separate release work. The adapters in this repository are source integrations; their checked-in presence is not evidence of marketplace publication or runtime testing on every target host.
