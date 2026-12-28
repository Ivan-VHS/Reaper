# Reaper Spectrum Everywhere

**Status:** integration package and public contribution branch  
**Scope:** Reaper language IDE, Reaper Studio, native Studio, VS Code, browser source viewers and common web highlighting frameworks.

## One semantic contract

The canonical role registry lives in reaper/syntax_spectrum.py. It publishes dark, light and high-contrast palettes independently from MORA product-shell colours. The role keys are stable across adapters:

declaration, control, function, type, string, constant, number, import, reserved, builtin, operator, pipeline, punctuation, comment, identifier, property, parameter, escape, invalid.

Syntax classification never changes the grammar or grants runtime support. Catalog-only reserved words remain muted and distinct from implemented constructs.

## Native surfaces

- **Reaper IDE / Tk Studio:** reaper.ide_support.highlight_spans() returns semantic spans and reaper.ui_theme.syntax_palette_for() supplies the active role colors.
- **Native Win32 Studio:** the native editor classifies Reaper lexer tokens into the same Spectrum color families. UTF-8 source offsets are translated to UTF-16 RichEdit offsets before formatting.
- **VS Code:** .rpr and .most keep their existing language IDs and extension ownership. Three Spectrum themes are registered.

## Browser and web-editor surfaces

| Host / editor | Integration |
|---|---|
| GitHub and Gists | Local browser extension |
| GitLab, Bitbucket, Codeberg, SourceHut | Local browser extension on supported source blocks |
| PrismJS | Grammar + CSS |
| highlight.js | Language module |
| Monaco Editor | Monarch tokenizer + dark/light themes |
| CodeMirror 6 | StreamLanguage + HighlightStyle |
| Shiki | Reuses the TextMate grammar |
| Rouge | Custom lexer for self-managed Rouge hosts |
| TextMate-compatible editors | Canonical source.reaper grammar and themes |

Use the browser extension for supported hosted source views. For embedded code blocks on another site, the site must explicitly register one of the Prism/highlight.js/Monaco/CodeMirror adapters or label code as Reaper. There is no safe universal mechanism that can force third-party websites to load a custom grammar.

## Distribution and adoption

The repository contains contribution material for GitHub Linguist and Rouge. Public hosted services must separately accept and deploy those upstream changes. The upstream proposal attempts require maintainer review; no GitHub.com or GitLab.com deployment is claimed until an upstream release ships.

VS Code themes can be used from the checked-in extension source. Marketplace publication requires a verified publisher account and a release operation. The browser extension can be loaded unpacked for local testing; Chrome Web Store / Firefox Add-ons publication and signing remain release steps.

## Compatibility rules

- .rpr is the canonical Reaper source extension.
- .most retains the existing Reaper/MOST compatibility integration.
- The TextMate scope remains source.reaper.
- The Reaper comment marker remains #.
- Function/type/parameter/property roles are semantic presentation metadata, not new parser rules.
- Theme changes must not overwrite MORA shell chrome, diagnostic status colours, source text or data visualizations.

## Verification

Run the focused conformance suite:

    python -m unittest tests.test_reaper_spectrum tests.test_spectrum_web_adapters -v

Then run the repository's normal CI and the native Windows Studio build on a Windows runner. Third-party rendering must also be smoke-tested inside each supported host version.
