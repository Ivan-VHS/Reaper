# TextMate / compatible editor support

Files:
- `Reaper.tmLanguage.json` — TextMate grammar for canonical `.rpr` and opt-in `.rpr2` source, scope `source.reaper`.
- `Most.tmLanguage.json` — separate grammar for the Russian `.most` profile, scope `source.most`.
- `KA.tmLanguage.json` — separate grammar for the Ukrainian `.ka` profile, scope `source.ka`.
- `Reaper-MORA-Dark.tmTheme` — MORA Dark theme for Reaper's source scopes.

Install the grammars and theme in a TextMate bundle or an editor that supports TextMate JSON grammars and `.tmTheme` palettes. Do not register `.most` with the canonical Reaper grammar.

These grammars provide editor presentation only. Reserved catalogue words remain visually distinct and do not become implemented parser productions.

GitHub.com language-bar recognition is a separate upstream process. See [the Reaper Linguist contribution kit](../../integrations/github-linguist/README.md).
