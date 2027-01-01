# TextMate / compatible editor support

Files:
- `Reaper.tmLanguage.json` — TextMate-compatible JSON grammar for `.rpr`, `.rpr2` and `.most` using the shared `source.reaper` semantic scopes.
- `Reaper-MORA-Dark.tmTheme` — MORA Dark theme for these scopes.

Install both the grammar and the theme in a TextMate bundle or an editor that supports TextMate JSON grammars and `.tmTheme` palettes. Register `.rpr`, `.rpr2` and `.most` with the Reaper grammar, then select **Reaper — MORA Dark** as the theme.

The grammar is editor presentation only. Reserved catalogue words remain visually distinct and do not become implemented parser productions. GitHub.com language-bar recognition is separate; see [GitHub Linguist readiness](../../docs/GITHUB_LINGUIST_READINESS.md).
