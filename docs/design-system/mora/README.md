# MORA — Reaper desktop and mobile interface system

**Canonical identity:** MORA  
**Themes:** MORA Light · MORA Dark  
**Scope:** Reaper Studio and compatible desktop, tablet, mobile, browser, editor and documentation surfaces  
**Token source:** `tokens.v1.json`

MORA is the design system. Cable, Jack Harper / the Illusive Man, Ging Freecss and Shanks are visual reference families used as controlled accent sources inside MORA; they are not separate product identities or themes. The default MORA product shell remains distinct from all character accent families.

## Visual direction

MORA combines the clarity and restraint of a command workstation with two historical interaction memories:

- **Pocket PC / Windows Mobile 2003:** compact title/context region, direct task navigation, contextual bottom command bar, left/right softkey grammar, short hierarchical paths and explicit Back actions.
- **Windows XP:** recognizable blue title chrome, clear active tabs, subtle gradients, readable affordances, modest dimensional buttons, taskbar/status bar and tactile pressed/disabled states.

Neither period is copied literally. Fixed 240px layouts, tiny type, low hit targets and stylus-only interactions are not retained. The modern interface must reflow and scale for current displays, accessibility APIs and input modes.

## Character-derived accent families

| Family | Palette cues | Appropriate use |
|---|---|---|
| Cable | Gunmetal, titanium, field olive, brass, amber and ember | Hardware, diagnostics, telemetry and measured system state |
| Jack Harper / Illusive Man | Deep navy, spectral blue, ice and champagne | Command hierarchy, selection, navigation and focused work |
| Ging Freecss | Forest, pine, moss, khaki, parchment and sky | Exploration, knowledge, collections and discovery |
| Shanks | Oxblood, wine, crimson, linen and gold | Rare emphasis, critical decisions and destructive actions |

Use one persona accent per surface or user-selected preference. Reaper Studio exposes the MORA base, Cable, Jack Harper / Призрак, Ging Freecss and Shanks accents under **View → Акцентное семейство MORA** and persists that choice beside the theme. Keep danger, warning, success and information colors reserved for their actual semantic states. Never indicate status by color alone.

## Theme architecture

- **MORA Dark:** graphite-black shell, warm gold action, Reaper purple product accent and teal secondary identity.
- **MORA Light:** porcelain/soft-silver surfaces, dark readable text and contrast-safe versions of all semantic colors.
- **High contrast:** explicitly stronger borders, focus and text colors; no reliance on shadows or gradients.

The accent family is an independent token from theme mode. Changing the persona accent must not change the active light/dark theme, alter status semantics or change Reaper language behavior.

## Desktop composition

At expanded width, the shell may contain a title bar, global navigation rail, workspace sidebar, command header, primary work surface, optional inspector, bottom output/diagnostics drawer, status bar and taskbar. Keep the main work surface dominant. The inspector is contextual, not a permanently competing second application.

Use density intentionally: compact for high-information professional lists, comfortable for general work, touch for hybrid pen/touch systems. Tooltips supplement labels; they never replace essential action names.

## Tablet and compact desktop

Use an 8-column grid at medium widths. Collapse the inspector into a tab, drawer or secondary route when the primary content would become too narrow. The navigation rail may become a compact icon rail with accessible names. Preserve keyboard navigation and allow touch targets to expand independently of visual density.

## Mobile and Pocket interaction grammar

At compact width, use a top application bar, one primary task surface, and a contextual bottom command bar or bottom navigation. Two primary contextual actions may be presented as left/right softkey positions, but retain visible text labels. Detail views use explicit Back navigation. Secondary inspection, filters and contextual tools move into a bottom sheet or full-screen route rather than squeezing a desktop sidebar onto the phone.

Account for safe-area insets and the software keyboard. Keep the active field and its validation message visible when the keyboard opens. Do not require drag, hover, right-click or long-press to discover a critical action.

## Component coverage

The CSS layer includes shell chrome, title bar, window controls, toolbar, desktop rail/sidebar/inspector, mobile app bar/bottom bar/softkeys, cards, metrics, tables, lists, form fields, buttons, segmented controls, badges, alerts, progress, menu, dialog, sheet and status surfaces.

A component contract must define its default, hover, focus-visible, pressed, selected, disabled, loading, invalid and read-only states where applicable. Overlay behavior must include escape/back dismissal, focus return and accessible names.

## 2026 interaction and accessibility requirements

- Interactive targets: at least 48px for touch; 24px for precise pointer targets, subject to native platform requirements.
- Visible keyboard focus and logical focus order.
- Text contrast target: 4.5:1 for normal text and 3:1 for large text/UI graphics where applicable; run automated and manual verification.
- Reflow and zoom through 400% without losing essential actions or forcing two-dimensional scrolling for ordinary reading.
- Screen-reader names, state, value and error announcements; support voice and switch access.
- Reduced motion, OS text scaling, system IME, safe areas, keyboard avoidance and high-contrast preferences.
- Never use hue alone to communicate a state; pair color with label, icon, shape or explicit text.

## Syntax highlighting

Reaper syntax colors are owned by **Reaper Spectrum** and remain stable across native Studio, TextMate-compatible editors, VS Code, terminal renderers, LSP clients and browser adapters. The canonical role palettes are in `reaper/syntax_spectrum.py` and are mirrored in the `syntax` object of `tokens.v1.json`; MORA shell accents must never recolor source tokens.

Implemented declarations, flow control, imports, literals, types, functions, operators and punctuation each have distinct colors. Catalog/reserved syntax is intentionally muted so an editor does not imply that a reserved word has an executable parser production. Lexical coloring never validates or executes code.

## Implementation boundaries

The token JSON is platform-neutral. CSS is an adapter for web surfaces and a visual test bed. Native desktop/mobile renderers must map semantic roles to native controls and accessibility APIs; CSS is not a runtime dependency of the native shell. Windows theme APIs, iOS/Android native packaging and browser-store publication require their own adapters and release workflows. A responsive HTML specimen is not evidence that a native mobile app exists.
