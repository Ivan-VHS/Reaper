# NEXT-10 — MORA Reaper desktop and mobile UX 2026

**Branch:** `feat/reaper-mora-ui-ux-2026`  
**Scope:** MORA token architecture, expanded Reaper syntax highlighting, desktop/tablet/mobile component grammar and host integrations.  
**Status:** implementation in progress; gates below are evidence-driven.

## Known / inferred / unknown

- **Known:** MORA is the canonical system; the theme identities are MORA Light and MORA Dark.
- **Known:** Reaper's implemented v1 lexical comments use `#`, executable keywords are narrower than the full reserved/catalogue set, and editor highlighting must not imply parser support.
- **Known:** the existing Reaper desktop theme API and .rpr/.most ownership are public compatibility surfaces.
- **Inferred:** a shared semantic token model plus native/web adapters is the lowest-risk way to synchronize color and component behavior.
- **Unknown:** native Windows Mobile 2003/XP visual assets are not part of this repository; current mobile renderers/platform-specific packaging need separate evidence and build environments.

## Ten stages

| # | Stage | Acceptance gate | Risk / mitigation | Confidence | Status |
|---:|---|---|---|---|---|
| 1 | Re-read MORA naming, Reaper grammar and theme contracts | Record existing theme IDs, extension ownership, semantic lexicon and native renderer boundaries | Avoid importing stale branch assumptions | High | Complete |
| 2 | Define canonical MORA Light/Dark, contrast and persona accent tokens | Valid token schema; four reference families; semantic status remains independent | Color semantics collide; keep roles separate | High | In progress |
| 3 | Define Windows Mobile 2003 Pocket command grammar and XP shell heritage | Desktop, tablet and compact compositions documented without fixed legacy dimensions | Nostalgia can reduce usability; modernize sizes and reflow | High | In progress |
| 4 | Implement responsive component and shell primitives | Desktop/mobile states, safe-area, keyboard, density, focus and overlays present | CSS is not native UI; keep adapter boundary explicit | Medium | Planned |
| 5 | Expand native Reaper lexical roles | Declarations, control, import, constants, strings, numbers, types, builtins, functions, operators, punctuation, comments and reserved roles are distinct | Reserved tokens may look executable; muted separate role | High | Planned |
| 6 | Align native Studio and VS Code/TextMate palette | Same semantic roles in native editor and VS Code; .rpr/.most language ownership unchanged | Shared .most mode; test compatibility explicitly | Medium | Planned |
| 7 | Add contrast and interaction regression tests | Validate syntax pairs, semantic UI pairs, touch sizing and responsive selectors | Static checks do not replace visual audit | Medium | Planned |
| 8 | Run targeted tests and full affected Python suite | Exact command results recorded; failures diagnosed, no unverified claims | Optional host UI unavailable in CI; separate smoke test | Medium | Planned |
| 9 | Document installation, integration and platform limitations | Native/web ownership, accessibility and packaging boundaries are explicit | No OS-wide automatic theme injection | High | Planned |
| 10 | Review diff and open pull request | PR based on current main, no merge or release without checks/review | Main may advance; use focused branch and review | High | Planned |

## Execution log

- New branch created from the current `main` ref: `feat/reaper-mora-ui-ux-2026`.
- The earlier syntax PR #603 is separate and has diverged from current `main`; this work is intentionally based on a fresh branch.
