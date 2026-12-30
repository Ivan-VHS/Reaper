# REAPER — visual concept refresh

**Status:** concept art and implementation direction only. This file and `concept-board.svg` are not evidence that the current application already renders this UI.

## Direction

A composed, premium workstation for **flow foundry**: compact navigation, confident type, one dominant work surface and a calm inspector. Keep density where the task needs it; remove decoration that competes with the work.

**Product accent:** `#B9A8F2`. Use it as a restrained identity signal, not as a replacement for warning, failure, success, measurement, waveform, scientific-series or other domain semantics.

## Layout and materials

- Stable application frame, compact context bar and clear current-location navigation.
- 8 px spacing rhythm; 12–16 px panel geometry; 44 px preferred interactive targets.
- Dominant working canvas plus collapsible contextual inspector; reflow to one column on narrow screens without losing actions or state.
- Opaque, high-contrast editors, logs, evidence tables, plots and audio surfaces. Glass is limited to transient chrome.
- Inter/system UI for navigation and reading; system monospace for code, IDs, measurements and timelines.
- Fine borders, restrained elevation, one active accent plane. No decorative glitch, excessive blur or bloom.

## Interaction quality

- Visible hover, pressed, selected, disabled and keyboard-focus states; status never relies on colour alone.
- WCAG AA contrast target of 4.5:1 for normal text; visible focus on all supported themes.
- Honor reduced-motion preferences. Motion is optional feedback, never required for navigation or task completion.
- Preserve product APIs, data formats, keyboard behavior and verified capability boundaries.

## Product-specific navigation

- Studio
- Projects
- Source
- Compiler
- Diagnostics

## Adoption boundary

Implement through the repository's current toolkit and source-of-truth architecture. Do not ship the SVG as a screenshot background or substitute it for functioning UI. Record build and visual-regression evidence separately from this concept.
