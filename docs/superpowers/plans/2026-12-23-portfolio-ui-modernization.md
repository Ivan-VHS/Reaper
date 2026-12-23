# Portfolio UI Modernization Implementation Plan

## Goal and constraints
Deliver a complete shared visual grammar for current web/Mora work surfaces, with local adapters where the common layer is not currently loaded. Preserve every event handler, data contract, navigation route, form field, keyboard shortcut, offline boundary, and device/security behavior. Work only on feature branches; never update protected main branches.

Spec: docs/superpowers/specs/2026-12-23-portfolio-visual-modernization.md

## Task 1 — Shared visual foundation
Files: design-system/ivhs-concept-2027.css; design-system/mora/tokens.css; design-system/mora/components.css.
- Add consistent windows/dialogs, toolbars, sidebars, cards, catalog filters, settings controls, forms, tables, semantic badges and responsive empty states.
- Replace outdated blue XP titlebar/taskbar treatments in the Mora component adapter with graphite and restrained yellow.
- Preserve dark/light/high-contrast behavior and semantic status colors.
Verification: CSS delimiter sanity check, token/selector checks, inspect exact diff.

## Task 2 — App-specific surfaces
Files: DAK desktop and ecosystem Mora adapters; Reaper Mora component preview/tokens; Pytyliki native Win32 theme headers and JSON palette; Kaskad native Tk triad profile; Kungen, Kaskad and SAM mini-app catalog stylesheet links; shared stylesheet copies in each connected repository.
- Normalize the Mora muted/secondary colors and wallpaper treatment without changing the existing app shell or behavior.
- Load the shared visual layer for Kungen's local mini-app catalogue.
- Confirm existing stylesheet cascade order remains intact for DAK, Reaper Memento, Pytyliki, SAM, VentuSample, OPlague and Kaskad.

## Task 3 — Verification and delivery
- Validate CSS delimiters for all shared stylesheet copies and local adapters; validate the Pytyliki theme JSON by parsing it; inspect native token/header compatibility.
- Validate every new relative stylesheet target against the branch file tree and confirm the `<link>` appears on the intended page.
- Review complete per-repository diffs for behavior changes and accidental content changes.
- Run browser rendering, native builds, and project test suites where an execution workspace is available. Until those are run, report visual/runtime QA as incomplete and do not claim CI success.
- Keep all changes on review branches; do not merge protected main.

## Rulings
- Use a shared CSS component layer plus local adapters instead of eight independent redesigns. Reason: identical controls can be polished once while domain-specific layouts remain owned by each product. Cost if wrong: a selector conflict may affect an app page; mitigate with scoped semantic selectors and per-repo review.
- Do not claim native C/Win32, Tk or Qt screens are covered by web CSS. Reason: they use different rendering systems. Cost if wrong: scope might be under-reported; mitigate by explicitly listing native GUI targets as a follow-up adapter phase.


## Runtime verification status

Static checks completed in this session: shared stylesheet copies and local CSS adapters have balanced braces/parentheses; newly added relative stylesheet links resolve to files in their repository trees; the Pytyliki theme JSON was parsed during serialization. No browser screenshot inspection or native executable build was performed. GitHub Actions results for these branch heads are still pending/queued and several auxiliary workflows report failures; no all-green result is established. Treat these as visual changes staged for review, not a fully runtime-verified release.
