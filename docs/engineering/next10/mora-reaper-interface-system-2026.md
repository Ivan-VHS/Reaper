# NEXT-10 — MORA Reaper desktop and mobile UX 2026

**Branch:** `feat/mora-reaper-ux-2026`  
**Scope:** MORA token architecture, expanded Reaper syntax highlighting, desktop/tablet/mobile component grammar and host integrations.  
**Status:** implementation assembled on a fresh `main`-based branch; automated and host-runtime validation remains a release gate.

## Known / inferred / unknown

- **Known:** MORA is the canonical system; the theme identities are MORA Light and MORA Dark.
- **Known:** Reaper's implemented v1 lexical comments use `#`, executable keywords are narrower than the full reserved/catalogue set, and editor highlighting must not imply parser support.
- **Known:** the existing Reaper desktop theme API and .rpr/.most ownership are public compatibility surfaces.
- **Inferred:** a shared semantic token model plus native/web adapters is the lowest-risk way to synchronize color and component behavior.
- **Unknown:** native Windows Mobile 2003/XP visual assets are not part of this repository; current mobile renderers/platform-specific packaging need separate evidence and build environments.

## Ten stages

| # | Stage | Acceptance gate | Risk / mitigation | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Re-read MORA naming, Reaper grammar and theme contracts | Existing theme IDs, extension ownership, semantic lexicon and native renderer boundaries recorded | Avoid stale branch assumptions | High | Complete |
| 2 | Define canonical MORA Light/Dark, contrast and persona accent tokens | Versioned token schema, four character families, neutral MORA accent and independent semantic status colors | Keep status semantics separate | High | Implemented |
| 3 | Define Windows Mobile 2003 Pocket command grammar and XP shell heritage | Desktop, tablet and compact compositions, title chrome, softkeys and reflow rules documented | Modernize legacy dimensions and input expectations | High | Implemented |
| 4 | Implement responsive component and shell primitives | Responsive HTML/CSS specimen includes desktop/tablet/mobile shell, safe areas, bottom commands, task/status bars, controls, dialogs and sheets | CSS specimen is not a native mobile renderer | Medium | Implemented as web adapter |
| 5 | Expand native Reaper lexical roles | Native scanner distinguishes declaration, control, import, constants, strings/escapes, numbers, types, functions, runtime builtins, operators, comments, punctuation and reserved roles | Reserved words must not imply parser support | High | Implemented; CI pending |
| 6 | Align native Studio and VS Code/TextMate palette | Reaper Studio selects MORA colors and persona accents; VS Code, browser/GitHub, Pygments, Sublime, TextMate and Vim adapters are present; `.rpr`/`.most` ownership retained | Host applications require separate smoke tests | Medium | Implemented; host smoke tests pending |
| 7 | Add contrast and interaction regression tests | Test token roles, contrast, accent scales, responsive selector coverage, persistence and compatibility | Static tests do not replace visual review | High | Tests added; CI pending |
| 8 | Run targeted tests and full affected Python suite | Exact CI results recorded and failures diagnosed | Host UI unavailable in headless CI | Medium | Pending CI result |
| 9 | Document installation, integration and platform limitations | Native/web ownership, accessibility requirements, adapter setup and boundaries are explicit | No OS-wide automatic injection | High | Complete |
| 10 | Review diff and open pull request | PR based on current `main`; no merge or release without checks/review | Watch `main` movement and run review | High | Ready for PR |

## Execution log

- Created fresh branch `feat/mora-reaper-ux-2026` from current `main` after auditing mainline drift.
- Added canonical MORA tokens, responsive CSS components, interactive preview and implementation documentation.
- Added semantic Reaper highlighting in Studio plus VS Code, GitHub/Gist browser, Pygments, Sublime, TextMate and Vim/Neovim adapters.
- Added persisted MORA accent selection in Reaper Studio: MORA base, Cable, Jack Harper / Призрак, Ging Freecss and Shanks.
- Preserved the existing `most` VS Code language ID and `.rpr` / `.most` extension ownership.
- Local structure checks and syntax-token contrast calculations completed; automated suite and host-specific runtime checks remain pending.
