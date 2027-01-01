# IVHS Unified UI/UX 2026 — shared product interface contract

**Maintainer:** Ivan-VHS  
**Status:** normative shared design and interaction contract  
**Scope:** first-party desktop, web, mobile and documentation surfaces  
**Canonical sources:** `design-system/IVHS_COLOR_SYSTEM_V1.md`, `design-system/ivhs-color-system-v1.json`, `design-system/TYPOGRAPHY_SYSTEM_V1.md`, `design-system/typography-v1.json`, and `docs/UTKA_UNIFIED_UI_UX_2026.md`.

This contract aligns the visual grammar and interaction behavior of the portfolio. It does not make every product look or behave like the same application. Each product keeps its own purpose, information architecture, approved identity and domain vocabulary.

## 1. Design direction

Use **IVHS Unified Design — Noir / White / Solar** as the shared foundation: quiet high-contrast workspaces, black/white/graphite structure, a deliberate solar-yellow action accent, precise editorial typography, clear grids and restrained visual effects.

Real content and the primary task own the screen. Decorative chrome stays secondary. A code editor, evidence inspector, audio workstation, mathematical reader, operating-system desktop and learning environment must not be forced into the same layout.

## 2. Source of truth and precedence

Use the machine-readable color and typography files as token sources. CSS, Qt, Tk, native C, web and mobile resources are adapters, not competing token catalogs.

When sources disagree, apply this order:
1. Product truth, security boundaries, data meaning, safety and platform conventions.
2. Shared interaction, accessibility, motion and layout contract.
3. Canonical semantic tokens and typography roles.
4. Product-owned identity profile and visual atlas.
5. Optional decorative effects.

Product-specific accents may map to shared semantic roles. They may not alter the meaning of success, warning, error, focus, selection, proof status, diagnostics, measurements or other domain signals. Do not invent brand colors or replace an established identity as a side effect of a component refresh.

## 3. Shared visual foundation

### Color
Consume semantic roles such as `page`, `surface`, `raised`, `text`, `secondary`, `muted`, `border`, `brand`, `onBrand`, `focus`, `selection`, `success`, `warning`, `error` and `info`.

- Support light and dark surfaces where the product and host platform require them.
- Text on yellow uses dark ink; yellow is not used for sustained body copy.
- Status is always communicated with text, icon, shape or pattern as well as color.
- Never recolor charts, proof markings, measurements, waveforms, syntax meaning, evidence severity or user-authored media to match a theme.
- Verify contrast on the actual foreground/background pair; a token is not automatically accessible on every surface.

### Typography
Follow UTS-30 by semantic role:

| Role | Preferred direction |
|---|---|
| Interface and controls | Inter |
| Engineering hierarchy | IBM Plex Sans |
| Long-form documentation | Source Sans 3 |
| Research reading | Literata |
| Source code and diagnostics | JetBrains Mono |
| Measurements and tabular values | IBM Plex Mono |
| Short display headlines | Archivo Black, sparingly |

Provide script-safe system fallbacks. Decorative or handwritten faces are for short identity artwork only, never controls, code, diagnostics, evidence or long paragraphs. Verify licensing, availability and fallback on target platforms.

### Geometry and density
- Use a 4 px base spacing scale; preferred steps are 4, 8, 12, 16, 24, 32 and 48 px.
- Keep 8 px as the common layout rhythm.
- Use 40–44 logical px for frequent desktop actions and at least 44 px for touch actions where practical.
- Dense data tables may be compact only when labels, hit targets and reading remain usable.
- Align panels to a deliberate grid; avoid gratuitous nested cards and decorative dividers.

## 4. Shared component and interaction grammar

| Pattern | Shared behavior |
|---|---|
| Application shell | Shows product identity, current workspace and genuine session state |
| Primary navigation | Stable order, visible location and predictable keyboard access |
| Work surface | Gives the primary task the largest, clearest area |
| Context inspector | Shows selected-object facts, provenance, units and status |
| Context actions | Places labeled actions beside the object they affect |
| Search and command entry | Makes scope visible and preserves queries across navigation |
| Dialog and confirmation | Explains consequences and offers safe cancellation |
| Feedback and status | Distinguishes idle, loading, stale, partial, success, warning and failure |
| Empty state | Explains what is absent without fabricating records |
| Data table | Keeps units, sorting, selection and row actions explicit |

Interaction rules:
- Keep one primary task surface, one contextual inspector and collapsible secondary tools where useful.
- Show the scope of destructive actions before execution.
- Preserve user work; provide undo or recovery when the data model supports it.
- Announce completion only after the operation completes.
- Never simulate telemetry, progress, online state, test results or backend availability.
- Keyboard focus, hover, pressed, selected and disabled states are distinct.
- Dialogs handle Escape safely and restore focus to the invoking control.
- Prefer native platform controls where they improve accessibility, input behavior or reliability.

## 5. Product profiles — shared grammar, separate jobs

| Product | Primary surface | Product-specific responsibilities |
|---|---|---|
| **DAK / Mora** | Desktop shell and system workspace | Desktop navigation, window management and OS state |
| **Reaper** | Source-first editor and compiler workspace | Source readability, diagnostics, debugger and Check / Run / Debug distinctions |
| **Pytyliki** | Native diagnostics and measurement workbench | Units, processor data, evidence provenance and truthful measurement state |
| **OPlague** | Hardware evidence and lifecycle workbench | Read-only inspection versus explicitly approved system-changing actions |
| **VentuSample** | Audio and sample-production workstation | Transport, tracks, mixer, waveforms, audio meters and media workflows |
| **Kaskad** | Mathematical and research reading environment | Notation, assumptions, proof status, counterexamples and source attribution |
| **SAM** | Repository and merge-control console | Eligibility, CI, reviews, queue state and audit history |
| **KUNGEN** | Learning, reference and practice environment | Lesson progression, technique terminology and instructional hierarchy |

The common system does not authorize feature migration between products. Audio-engine and audio-production modules belong only to VentuSample. Other products may reference media when required, but must not acquire audio subsystems as a consequence of visual convergence.

## 6. Accessibility, responsiveness and motion

Target WCAG 2.2 AA:
- 4.5:1 contrast for normal text and 3:1 for large text and essential non-text control boundaries.
- Full keyboard operation, visible focus, meaningful accessible names and correct label/control associations.
- Logical focus order, focus restoration and screen-reader announcements for completed actions.
- No state conveyed by color, hover or motion alone.
- Validate 100%, 125%, 150% and 200% scaling, narrow layouts, localization expansion and keyboard-only operation.
- Respect OS high-contrast, text-scaling and reduced-motion settings.

Motion budget:

| Event | Target |
|---|---:|
| Direct acknowledgement | 0–40 ms |
| Hover, focus and small state change | 80–140 ms |
| Pane transition | 160–240 ms |
| Context transition | 260–380 ms |
| Reduced-motion replacement | No spatial movement; retained fades at most 80 ms |

Motion is feedback, not decoration. Avoid perpetual animation, flashing, ambient particles, parallax and blur over source, logs, measurements, evidence, formulas or waveforms. Eco mode suppresses nonessential refresh and visual effects. Presentation code never enters DSP, compiler, kernel, hardware inspection, merge-policy, proof-validation or other domain-critical worker paths.

## 7. Reaper Studio native implementation

Reaper Studio remains a native Tk desktop application. Use native host controls, keyboard focus, text selection, menus and file dialogs. Do not replace the desktop entry point with HTML, a browser shell or a WebView.

Keep the editor-first hierarchy: source text is primary; output, variables, debugger context and secondary tools remain reachable without dominating the workspace. Preserve Check, Run, Debug, Continue, Step and Stop as distinct operations, along with Ctrl+O, Ctrl+S, F5, Shift+F5 and F9. Visual work must not alter language semantics, runtime scheduling, compiler behavior, embedded builds or debugger timing.

## 8. Adoption and verification

This document is a design contract, not a claim that every pattern is already implemented. A product reports a pattern as implemented only when the relevant screen, code path and test evidence exist.

For each adopted surface:
1. Map controls to semantic tokens and shared component behavior.
2. Preserve the product's own visual identity and domain semantics.
3. Test normal, hover, pressed, selected, disabled, focus, warning and error states.
4. Check contrast, keyboard-only use, scaling, localization and reduced motion.
5. Run existing tests and native desktop smoke checks.
6. Compare before/after captures at the same viewport and record deferred work.

Dark and default Studio surfaces use `#050505`, `#101010` and `#181818`.
Reaper retains blue for actions/navigation and red for critical operations. Keep
the editor opaque and source-first; do not place blur, parallax or ambient motion
over source, diagnostics or debugger state.


## MORA appearance normalization

Reaper exposes exactly two selectable appearance modes: `MORA Light` and `MORA Dark`. Historical settings `mora`/`night` resolve to Dark; `dawn`/`sunset` resolve to Light. These labels are migration aliases only and are not separate UI presets. The active session choice takes precedence over a new startup hand-off, while `MORA_THEME_MODE` supplies the initial mode before saved defaults.
