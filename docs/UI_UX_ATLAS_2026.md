# UI/UX Atlas 2026 — Reaper Studio

This document translates the Motion Lab and Botanical Atlas references into a production desktop design system. It combines editorial hierarchy, calm atmospheric surfaces, strong navigation, searchable content, clear empty states, accessible dialogs and responsive layouts without importing browser-only effects into native applications.

## Visual direction

The product follows the Sovereign Interface System: graphite/white structure, gold primary action and focus, and separate semantic status roles. Dark is the first-run default; an accessible light variant preserves the same action and status meanings.

| Profile | Page | Surface | Text | Primary |
|---|---|---|---|---|
| Profile | Page | Surface | Text | Primary |
|---|---|---|---|---|
| Sovereign Dark | #0A0A0A | #1A1A1A | #FFFFFF | #D4AF37 |
| Sovereign Light | #FAFAFA | #FFFFFF | #171717 | #D4AF37 |

Red #DC2626 is reserved for errors and destructive actions; success, warning and information retain their own semantic tokens. Light and dark modes share the same semantic action and status meanings.

## Layout and information hierarchy

- Keep a persistent application identity and a compact global action / appearance area.
- Use a clear page title, one-sentence context and a prominent primary action.
- Group related controls into named cards / sections; put advanced controls behind progressive disclosure.
- Use horizontal tabs or segmented navigation for peer workspaces; do not hide essential actions inside decorative menus.
- Keep primary workflow state visible: selected item, active tab, current file / project, operation state and last result.
- Let content reflow at narrow widths; preserve readable line lengths and usable hit areas rather than shrinking controls.

## Interaction patterns

- Search is scoped to the collection being searched. Preserve the query while filtering, show a specific no-results state, and provide a one-action reset.
- Dialogs have a clear title, concise explanation, explicit primary and cancel actions, Escape dismissal where safe, and focus returned to the invoking control.
- Toast / status feedback is non-blocking and announces completion only after the operation actually completes.
- Progress communicates indeterminate work honestly; never fabricate percentage, health, hardware or application telemetry.
- Tabs preserve their content state. Selection feedback is immediate; animations never delay a command or data operation.
- Use hover only as a supplement: keyboard focus and selected state must remain equally visible.

## Motion, atmosphere and performance

- Reuse the shared Motion System: bounded spring response, short transitions, persisted preferences and system reduced-motion support where the platform exposes it.
- Reduce Motion removes spatial movement. Eco suppresses nonessential refresh and effects. Both override expressive presentation.
- Do not copy the demo's endless pointer / gyro parallax, floating particles, constant shimmer, blur-heavy glass, click confetti or infinite animation loops into precision desktop workflows.
- Motion belongs to the UI thread only. It must not run in real-time callbacks, high-frequency data buffers, workers, benchmarks, device inventory, hashing or build execution.
- Prefer subtle surface elevation, borders, restrained reveal / fade and selected-tab feedback over ambient animation.

## Accessibility and quality gate

- All controls have accessible names; icon-only actions need tooltips / labels.
- Keyboard navigation, visible focus, Escape handling and sensible focus restoration are required.
- Target WCAG 2.2 AA contrast for text and controls. Do not rely on color alone for errors, selected state or progress.
- Prefer 40–44 px controls for frequent pointer actions; do not make essential targets smaller than 24 px.
- Respect OS theme and reduced-motion preferences; persisted app preferences must remain backward-compatible.
- Confirm that search empty states, loading, success, warning, error and disabled states are visually distinct.

## Product adaptation — Reaper Studio

**Native stack:** Python / Tkinter desktop IDE

Use an IDE-first hierarchy: project navigation, editor, output / debugger and language tools remain the primary workspaces. Keep Ctrl+F for editor search and Ctrl+K for a searchable command palette. Motion and theme controls belong under View; preserve editor contrast, line-number legibility, keyboard shortcuts and debugging feedback. Never animate interpreter, Node.js, embedded build or debugger worker execution.

The reference implementation is a design source, not a claim that every illustrated feature exists in this product. Hardware readings, processing metrics and operation status must always originate from real application data.


## 2026 desktop refinement

The native Studio surface now uses a compact, keyboard-first toolbar: New / Open / Save and Check / Run / Debug stay visible; project-folder, AST, debugger-step, JavaScript, embedded-C, plugin, theme and motion commands remain available from the specialist tools menu. This reduces always-visible control count without removing workflows or changing their command handlers.

Typography is deliberately utilitarian. System UI fonts label controls and panes; Cascadia Code remains reserved for source, console output, identifiers and line references. Script/display fonts are not used for IDE section headings. Tree rows and tabs use compact rhythm so more project and diagnostic context remains visible.

The Reaper palette retains its own semantic identity: blue is navigation / primary action, red is error / destructive feedback, and green / amber remain success / warning. The MORA profile is a separate DAK companion appearance: black / white / yellow, with red kept available for real error states. A host-provided \`MORA_THEME_MODE=light|dark\` is honored when the Studio process starts, while a Reaper-specific theme can still be selected explicitly.

Editor syntax colors remain readable but subordinate to source structure. The line-number gutter, caret, selection, diagnostics and focus ring derive from the active semantic palette rather than a hard-coded light gutter or a brand-color override.
