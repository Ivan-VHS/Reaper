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
Files: DAK desktop and ecosystem Mora adapters; Kungen mini-app catalog stylesheet link; shared stylesheet copies in each connected repository.
- Normalize the Mora muted/secondary colors and wallpaper treatment without changing the existing app shell or behavior.
- Load the shared visual layer for Kungen's local mini-app catalogue.
- Confirm existing stylesheet cascade order remains intact for DAK, Reaper Memento, Pytyliki, SAM, VentuSample, OPlague and Kaskad.

## Task 3 — Verification and delivery
- Validate CSS braces and JSON syntax for changed files; validate HTML stylesheet order and local link targets.
- Review complete per-repository diffs for behavior changes and accidental content changes.
- Open one pull request per repository; state exactly which native surfaces remain outside the shared CSS layer.

## Rulings
- Use a shared CSS component layer plus local adapters instead of eight independent redesigns. Reason: identical controls can be polished once while domain-specific layouts remain owned by each product. Cost if wrong: a selector conflict may affect an app page; mitigate with scoped semantic selectors and per-repo review.
- Do not claim native C/Win32, Tk or Qt screens are covered by web CSS. Reason: they use different rendering systems. Cost if wrong: scope might be under-reported; mitigate by explicitly listing native GUI targets as a follow-up adapter phase.
