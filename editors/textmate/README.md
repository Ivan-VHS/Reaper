# TextMate / compatible editor support

Files:
- `Reaper.tmLanguage.json` — TextMate grammar for canonical `.rpr` and opt-in `.rpr2` source, scope `source.reaper`.
- `Most.tmLanguage.json` — separate grammar for the Russian `.most` profile, scope `source.most`.
- `KA.tmLanguage.json` — separate grammar for the Ukrainian `.ka` profile, scope `source.ka`.
- `Reaper-MORA-Dark.tmTheme` — MORA Dark theme for the Reaper scope family.

Install the grammars and theme in a TextMate bundle or an editor that supports TextMate JSON grammars and `.tmTheme` palettes. Do not register `.most` with the canonical Reaper grammar.

The grammars are editor presentation only. Reserved catalogue words remain visually distinct and do not become implemented parser productions.

GitHub.com language-bar recognition is a separate upstream process. The Linguist contribution package, sample provenance, license declarations and live-adoption blocker are documented in [GitHub Linguist readiness](../../integrations/github-linguist/README.md).
