# NEXT-10: Reaper Ghost & Cable syntax distribution

**Scope:** shared `.rpr` syntax presentation across browser, editors, terminal and documentation.  
**Branch:** `feat/reaper-ghost-cable-syntax`  
**Status:** implementation and local adapter checks verified; PR #603 open; remote CI and browser-store publication are not claimed; GitHub-native support remains upstream-dependent.

## Known / Inferred / Unknown

- **Known:** `.rpr` is Reaper's canonical source extension; `.most` and `.rflow` are separate syntax profiles. The implemented v1 grammar uses `#` line comments, double-quoted strings, decimal/integer numbers, core statement words and a defined operator set.
- **Known:** The existing VS Code compatibility contract assigns both `.rpr` and `.most` to the `most` language ID; preserve that file ownership while using the Reaper grammar scope for accurate highlighting.
- **Known:** The Reaper LSP advertises lexical semantic tokens, but the current VS Code folder is syntax-only and does not auto-start an LSP client.
- **Known:** GitHub Linguist supplies GitHub.com's TextMate grammar registry; project-local grammar files are not automatically loaded by GitHub.com.
- **Inferred:** A TextMate grammar is the broadest practical shared editor grammar; additional browser, Pygments, Sublime/bat and Vim adapters cover environments that do not load TextMate bundles directly.
- **Unknown:** Whether/when an upstream Linguist contribution will be accepted; whether browser store review policies and signatures will permit public distribution; whether every JetBrains product/build exposes its TextMate Bundles plugin by default.

## Ten-stage rolling forecast

| # | Stage / outcome | Dependency and acceptance gate | Risk / contingency | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Audit canonical grammar, profiles, IDE packaging and tests | Read repository instructions and verify `.rpr` grammar, extension ownership and supported token categories | Multiple profile aliases; preserve `.most` grammar | High | Verified |
| 2 | Define Ghost–Cable token palette and scope taxonomy | Theme distinguishes implemented keywords, reserved words, literals, functions, types, operators and comments | Avoid implying unsupported grammar is executable | High | Verified |
| 3 | Add canonical TextMate `.rpr` grammar and VS Code registration | `.rpr` and `.most` both remain on the compatibility `most` language ID; that mode uses `source.reaper` grammar | Existing package test assumptions may need extension | High | Verified |
| 4 | Add VS Code color theme and package contribution | Theme JSON valid; extension manifest references exact paths | Package test currently asserts existing theme metadata | High | Verified |
| 5 | Add browser extension adapter | Manifest validates; content JS parses; no remote code or network calls | Site DOM differs; require high-confidence detection and explicit language tags | Medium | Verified (static checks) |
| 6 | Add terminal and editor adapters | Pygments formatter renders ANSI colors; Sublime/bat and Vim files parse structurally | Host editor syntax features vary | Medium | Verified (smoke checks) |
| 7 | Add cross-adapter distribution tests | JSON, manifest, files and mappings validated; negative cases reject wrong extension ownership | Some optional host toolchains may be unavailable | Medium | Verified (7 tests) |
| 8 | Run relevant native/Python/JS checks | Capture exact command outputs; fix issues before commit | Remote connector writes cannot run repository CI locally | Medium | Verified (local checks) |
| 9 | Document install steps and platform limits | Each integration has reproducible setup; GitHub limitation explicit | Marketplace/Safari packaging excluded | High | Verified |
| 10 | Review diff, publish feature branch and PR | One atomic commit on feature branch; PR opened against `main`; no merge or release | Branch checks and review may remain pending | High | PR #603 opened; checks pending |

## Execution and evidence log

- Repository is public and authenticated account has push/admin permissions.
- Feature branch was created from current `main` head `1d24c783df473169a169e788c4fa5c4f88476c05`; the PR is based on the current `main` branch head and reports mergeable.
- Pull request: [#603](https://github.com/Ivan-VHS/Reaper/pull/603).
- No source file is being changed to add runtime behavior; this task changes presentation and packaging only.

## Local verification evidence

- `node --check editors/browser/content.js` — passed.
- `python -m unittest tests.test_syntax_distribution -v` — 7 tests passed (including the preserved `.rpr` / `.most` ownership contract).
- Python JSON / AST / TextMate plist structural checks — passed.
- Pygments CLI smoke test emitted ANSI color sequences — passed.
- `yaml.safe_load` on the Sublime syntax — passed.
- Browser store loading, real browser DOM behavior, VS Code Extension Host activation, and remote GitHub Actions have not been verified in this environment.
