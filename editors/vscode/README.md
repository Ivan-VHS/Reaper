<p align="center"><picture><source media="(prefers-color-scheme: dark)" srcset="../../assets/readme/hero-banner-dark.svg"><source media="(prefers-color-scheme: light)" srcset="../../assets/readme/hero-banner-light.svg"><img src="../../assets/readme/hero-banner-light.svg" alt="Інструменти мови Reaper" width="720"></picture></p>

# Підтримка мов Reaper у Visual Studio Code

This extension folder provides syntax-only editor support for canonical Reaper `.rpr` sources, the compatible `.most` alias extension and GENREFLOW `.gen` sources. The existing `most` VS Code language ID intentionally retains both `.rpr` and `.most` extensions for compatibility, while its TextMate scope is `source.reaper`; this changes syntax coloring without changing file ownership.

## Ghost & Cable theme

[MORA visual system](../../design-system/mora/README.md) · [Reaper semantic syntax guide](../../docs/REAPER_MORA_SYNTAX.md) · [Reaper README](../../README.md) · [Studio and IDE contract](../../docs/REAPER_IDE.md) · [Feature and maturity matrix](../../docs/FEATURES.md) · [GENREFLOW domain](../../domains/genreflow/README.md)

## MORA editor themes

Choose **MORA Dark** or **MORA Light** from **Preferences: Color Theme**. Both themes share the Reaper semantic token scopes and editor chrome system. The existing **MOST White Red Blue** theme remains available. The `.rpr` and `.most` extensions remain registered to the existing `most` language ID for compatibility.

Файли `.ka` підсвічуються як україномовний профіль Reaper. Граматика розпізнає коментарі, рядки, числа, типи, оператори та українські ключові слова. Підтримка редактора відповідає за підсвічування й редагування; вона не є окремим компілятором і не запускає код автоматично.

1. Open this directory in VS Code.
2. Run `Developer: Install Extension from Location...` and choose this directory, or press `F5` to launch an Extension Development Host.
3. Open a `.rpr` file and select `Reaper` as its language mode if VS Code has not detected it.
4. Select `Reaper — Ghost & Cable` in the color-theme picker.

The extension is a syntax/theme package. It does not automatically start the Reaper language server, compiler, debugger or runtime. Those services retain their separate contracts.

## Supported surfaces

| Surface | Included integration | Boundary |
|---|---|---|
| VS Code | `.rpr` language ID, TextMate grammar, dark theme | No automatically activated LSP client |
| TextMate-compatible editors | Shared TextMate grammar | Each editor must load the grammar bundle |
| Browser | Separate optional browser extension | User must install/enable the extension |
| Terminal and static docs | Pygments lexer/style and Sublime syntax for `bat` | Pygments must be installed and configured |
| GitHub | Linguist contribution guidance | GitHub does not load an arbitrary grammar from a project repository |

See [REAPER_SYNTAX_DISTRIBUTION.md](../../docs/REAPER_SYNTAX_DISTRIBUTION.md) for setup instructions and platform limits.
