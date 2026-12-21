# GHOST CABLE — LEGACY FUTURE 2026

**Design system:** ivan-vhs.ghost-cable.v1  
**Scope:** desktop, tablet, mobile, web, browser extensions, Reaper Studio, terminals and documentation  
**Maturity:** foundational tokens, responsive CSS components and a specimen page are included; framework-native wrappers, Figma libraries and OS-wide theming are separate adapters.

## The design thesis

GHOST CABLE is a modern interface system with the visual memory of Windows XP and Pocket PC / Windows Mobile 2003. Its surfaces are engineered and layered, not flat; controls look tactile without requiring skeuomorphic chrome everywhere. The result must work with keyboard, mouse, touch, stylus, screen reader, voice control, display scaling, variable window sizes and reduced motion.

It is an original interpretation of broad character color cues, not a reproduction of copyrighted character artwork, logos, costume textures or exact UI assets.

## Five visual DNA sources

| Source | Visual traits | Design-system role |
|---|---|---|
| Cable — Deadpool 2 | Gunmetal, titanium, field olive, amber hardware, mechanical precision | Hardware surfaces, diagnostics, telemetry, utility panels |
| Jack Harper / The Illusive Man — Mass Effect | Near-black, deep navy, spectral blue, controlled champagne warmth | Main identity, command hierarchy, focused information |
| Ging Freecss — Hunter × Hunter | Forest green, moss, khaki, parchment, exploration calm | Discovery, workspace organization, knowledge and navigation |
| Shanks — One Piece | Oxblood, crimson, linen, restrained gold | Critical emphasis, leadership, premium editorial accent |
| Windows XP | Royal blue, green Start action, friendly gradients, tactile feedback, clear icons | Discoverability, action affordance, desktop chrome and warmth |

Use the archetypes as accent modes, not five simultaneous competing brands. The shell remains graphite / blue. Choose one persona accent per product surface or user preference. Semantic success/warning/error colors always retain their meaning.

## Palette architecture

The source of truth is **tokens.v1.json**. **tokens.css** publishes context-aware CSS variables for dark, light and high-contrast themes.

Reaper Studio exposes three native theme choices: `ghost-cable-dark`, `ghost-cable-light` and `ghost-cable-contrast`. These are opt-in profiles alongside the existing Mora Revival and atmospheric palettes; the original defaults are preserved.

- **Harper / Ghost blue** is the primary navigation, active-selection and focus family.
- **Cable olive** is secondary and suits selected secondary actions, environmental status or field-related metadata.
- **Cable amber** marks measured values, attention, hardware and warm accent actions.
- **Shanks crimson** is reserved for destructive actions, high-priority warnings and short high-value accents; never use it as a second primary brand color.
- **Ging green / khaki** identifies discovery, collections, learning and non-critical organic surfaces.
- **XP royal blue / Start green** inform taskbar and launcher affordances. Bright XP chrome is a controlled shell treatment, not a page-sized gradient.
- **Neutral titanium** carries text, borders and elevation.

Color must never be the only status indicator. Pair state with an icon, label, shape or textual explanation.

## Syntax-highlighting spectrum

The editor grammar uses the same character-derived color families:

| Syntax token | Dark token | Role |
|---|---|---|
| Implemented declarations | #73C2F0 | Harper spectral blue |
| Flow / control keywords | #E17A70 | Shanks scarlet |
| Import / export | #D5B477 | Ging khaki-gold |
| Reserved / catalog-only words | #BD927E | Muted warm alloy |
| Types | #9DD7E7 | Cold steel-cyan |
| Functions | #E4B17B | Cable copper |
| Built-ins | #E7C77C | XP hardware gold |
| Strings | #AFC58A | Field green |
| Numbers | #F0BD72 | Tactical amber |
| Constants | #91D4C3 | Cool green-cyan |
| Operators | #D98C8A | Oxide red |
| Comments | #91A0AA | Alloy gray |

Reserved words are deliberately distinguishable from implemented grammar constructs. Syntax color is presentation only and does not prove parser or runtime support.

## Windows Mobile 2003: what to preserve

Preserve the structural ideas:
1. **Top navigation / title band** — app identity, current context, essential system state.
2. **Today / home overview** — a glanceable, user-configurable summary of next tasks, recent work, status and shortcuts.
3. **Bottom command bar** — primary contextual action, secondary action, overflow and input affordance.
4. **Short, shallow navigation paths** — direct routes to Today, tasks, contacts, calendar, settings and applications, adapted to each product's information architecture.
5. **Pen-friendly menus and contextual actions** — long-press may reveal a context menu, but every action must also be available by visible controls or keyboard.
6. **Portrait, landscape and square/resize behavior** — reflow panels and commands instead of assuming a fixed device aspect ratio.

Do **not** preserve 240×320 as a hard-coded layout, tiny 8-point body copy, modal-only workflows, stylus-only actions, permanently visible soft keyboards or file-menu-heavy desktop navigation. The old platform's command bar is a useful pattern; its physical constraints are not modern product requirements.

## Windows XP: what to preserve

- Rich but controlled blue/green/gold color, softer radii and clearly layered surfaces.
- Tactile button states: bevel highlight, light gradient, hover glow and pressed feedback.
- Understandable application title bars, window controls, toolbars, status bars and task grouping.
- Familiar icon-plus-label navigation and discoverable Start / launcher affordances.
- Strong task hierarchy, high-quality iconography and purposeful visual grouping.

Modernize it by limiting glossy/gradient treatments to shell chrome, primary actions and selected containers. Content surfaces stay calm and readable. Do not imitate old pixel scaling, low-contrast disabled text or tiny toolbar hit areas.

## Desktop, tablet and mobile behavior

Breakpoints are content-driven: compact below 640 CSS px, medium 640–1023, expanded from 1024, wide from 1366 and ultra-wide from 1920. Always allow fluid resizing between these ranges.

| Range | Navigation | Content | Command placement |
|---|---|---|---|
| 320–639 | Bottom navigation / compact top bar | One column, full-width sheets | Sticky bottom command bar; respect safe areas |
| 640–1023 | Compact navigation rail or top navigation | 8-column grid, optional inspector drawer | Context toolbar, optional bottom action on touch |
| 1024–1365 | Persistent rail + content | 12-column grid, collapsible inspector | Top toolbar and contextual command bar |
| 1366–1919 | Sidebar, content and inspector | Multi-pane workspace | Full toolbar, status bar and optional taskbar |
| 1920+ | Same semantic layout; cap reading width | Max content width 1600; preserve whitespace | Keep actions near content, do not stretch controls |

Mobile is not a shrunken desktop. Recompose around the current task:
- replace persistent sidebar with bottom navigation or a compact drawer;
- place local actions in a bottom command bar / thumb-zone action;
- turn inspectors into sheets or full-screen detail pages;
- turn dense tables into labeled rows or horizontally scrollable data with pinned key labels;
- keep search, back, save and primary actions reachable;
- preserve keyboard focus when a drawer or dialog opens and closes.

## Pocket / XP shell grammar

A desktop shell may use title bar → menu / toolbar → workspace → status bar → taskbar. A touch-first compact shell may use top app bar → single focused workspace → bottom command bar / navigation. Do not show both a desktop taskbar and a mobile bottom bar at once.

A Pocket-style screen can expose two soft-key labels (for example **Back** and **New**) with an overflow action. Do not hide a critical action behind a long-press. System IME / on-screen keyboard behavior belongs to the host OS; the app must move or resize its content when the keyboard appears.

## Layout, type, density and touch

- Use a 4 px base spacing unit. The working rhythm is 8 / 12 / 16 / 24 / 32 / 48 / 64 px.
- Desktop dense mode: 36 px controls / rows for pointer-heavy workflows. Comfortable mode: 44 px. Touch mode: at least 48 px targets.
- At 320 px wide, no essential horizontal scrolling. Support 200% text enlargement and 400% page zoom through reflow.
- UI font stack: Segoe UI Variable → Segoe UI → Inter → system UI. Use native system fonts on each platform where appropriate.
- Code: Cascadia Code → JetBrains Mono → Consolas. Metadata may use Tahoma for a restrained legacy note, never for small body copy.
- Body: 15–16 px, 1.5 line-height. Metadata: generally 12–13 px. Respect platform text scaling.
- Touch targets: 48 px design target; 24×24 CSS px is the WCAG 2.2 AA minimum subject to its spacing/equivalent exceptions. iOS and Android native implementations should also respect their platform target guidance.
- Use keyboard shortcuts as accelerators, not exclusive access routes.

## Component catalogue

The components.css layer supplies foundational visual primitives for:
- buttons: primary, secondary, tertiary, danger, icon, split, loading and disabled;
- shell: title bar, window controls, top bar, sidebar, navigation rail, command bar, status bar and XP-inspired taskbar;
- content: cards, responsive grids, lists, selected rows, tabs, badges and chips;
- input: labeled text fields, selects, text areas, helper text and validation states;
- feedback: inline alerts, progress, skeleton loading and semantic status;
- overlays: menus, command palette, dialog and mobile bottom sheet;
- editor: code specimen colors aligned with the Reaper TextMate theme.

Framework-specific wrappers must retain semantic HTML or native accessibility primitives. A CSS class is not an accessibility implementation.

## Interaction and accessibility rules

- Every action works by its visible control and is keyboard reachable; gestures only supplement.
- Keyboard focus is persistent, visible and not represented by color alone.
- Focus, hover, pressed, selected, disabled, busy, error and destructive states are distinct.
- Never communicate error/success through color alone. Use labels and icons.
- Mobile primary targets are 48×48 CSS px as the design target. Never reduce the target below the applicable platform minimum.
- Support system dark/light choice, high contrast, text scale, reduced motion, screen readers, voice access, logical heading order, labels, accessible names and descriptive status announcements.
- Avoid hover-only disclosures, drag-only flows, color-only charts, auto-advancing carousels and interruptive motion.
- Use safe-area insets for bottom bars and sheets. Do not cover text fields with the software keyboard.
- Use native platform conventions for back navigation, context menus, window controls and keyboard shortcuts.

## Integration and maturity

- tokens.v1.json: canonical platform-neutral source tokens.
- tokens.css: CSS variable adapter with three contrast themes and five optional accent modes.
- components.css: responsive component and shell primitives.
- preview.html: responsive visual specimen / integration reference.
- VS Code theme: syntax-token implementation.
- TextMate grammar: source scopes for .rpr.
- Browser, Pygments, TextMate and Vim adapters: aligned syntax palette.

This package does not install or configure other applications automatically. Browser store, VS Code Marketplace, JetBrains plugin, Figma library and OS-wide system-theme publication require separate packaging and release work.
