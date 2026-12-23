# IVHS Unified Visual System 2027

**Status:** proposed canonical cross-repository design contract  
**Version:** 1.0.1  
**Owner:** Ivan-VHS  
**Applies to:** product interfaces, desktop shells, web surfaces, documentation, project websites, release pages and visual assets  
**Machine-readable source:** [ivhs-unified-design-tokens-2027.json](ivhs-unified-design-tokens-2027.json)

## 1. Intent

Unify the Ivan-VHS product family without flattening its products into one anonymous template. The system combines three compatible directions:

1. **Neo-Industrial** is the shared construction language: strong grids, precise geometry, visible structure, restrained materials and purposeful information density.
2. **Total Noir** is the dark presentation mode: graphite surfaces, chalk typography and a controlled signal accent.
3. **Editorial Minimal** is the light presentation mode: warm paper, clean typography, generous reading space and clear documentation hierarchy.

These are not competing themes. Neo-Industrial defines how components are built; Noir and Editorial define how those components are presented. A product skin supplies its own brand accents and signature graphics without replacing the shared interaction and accessibility rules.

## 2. Product goals and boundaries

### Goals

- Give all products one recognizable family resemblance.
- Reuse the same spacing, typography roles, focus behavior, control grammar, layout principles and semantic state vocabulary.
- Support dark technical workspaces and light editorial/reading surfaces.
- Preserve each product's own logo, name, accent palette and domain-specific graphic signature.
- Make visual states truthful: no fake progress, fabricated telemetry, misleading health indicators or decorative severity changes.
- Keep the system portable across native desktop, browser, mobile and static documentation.

### Non-goals

- Rewriting application architecture, runtime, DSP, kernel, compiler, proof engine, merge policy or device-management behavior.
- Replacing a product's identity with a single yellow theme.
- Requiring one UI framework, one component library or remote font loading.
- Claiming that a documented design pattern is implemented before its real surface is changed and verified.
- Making offline products depend on a network service.

## 3. The combined design architecture

### 3.1 Neo-Industrial construction grammar

Use a clear structural hierarchy:

- One dominant task surface.
- One contextual inspector or supporting information plane.
- Secondary navigation and tools that can collapse without hiding essential state.
- Rectangular, precisely aligned panels; thin purposeful dividers; stable opaque content surfaces.
- Restrained elevation; no ornamental glass over dense data.
- A visible distinction between controls, content, selected state, status and metadata.
- Product-specific geometry only in its own artwork and signature elements.

Avoid gratuitous gradients, random glow, noisy backgrounds, decorative 3D, perpetual motion, excessive rounded consumer-app cards and fake terminal aesthetics.

### 3.2 Total Noir mode

Default for precision and engineering workspaces where dark mode is appropriate.

- Page: Obsidian Ink `#050505`.
- Main surface: Carbon Signal `#141414`.
- Raised surface: Asphalt Core `#1F1F1F`.
- Active surface: Graphite Slate `#2E2E2E`.
- Primary text: Pure Chalk `#FFFFFF`.
- Secondary text: Sandstone Cream `#F5EED6`.
- Muted text: Silver Hairline `#D4D4D4`.
- Structure: Iron Fog `#4A4A4A`.
- Shared action accent: Solar Punch `#FFE600`; text on this fill is dark ink.

Yellow is a signal, not wallpaper. Keep it to key actions, active selection, focus and a small number of important metrics. Do not recolor product data, warning severity, waveforms, code semantics or research evidence.

### 3.3 Editorial Minimal mode

Use for documentation, long-form reading, research publication, settings and product websites where light mode improves clarity.

- Page: Bright Ivory `#FCFBF7`.
- Main surface: Pure Chalk `#FFFFFF`.
- Raised surface: Alabaster Card `#F2F2F0`.
- Active surface: Lemon Mist `#FFF9B0`.
- Primary text: Pitch Black `#0A0A0A`.
- Secondary text: Graphite Slate `#2E2E2E`.
- Muted text: Iron Fog `#4A4A4A`.
- Structure: Silver Hairline `#D4D4D4`.
- Shared action accent: Solar Punch `#FFE600` with dark text.

Use yellow as a filled action or selected surface with dark text, not as small text on a light page. Use a dark focus outline on light surfaces. Long-form reading must retain comfortable line length and vertical rhythm.

### 3.4 Product skins

A product skin can override the accent and use its documented supporting colors. It cannot override semantic meaning, contrast requirements, focus visibility, spacing, typography roles, motion preferences or component behavior.

| Product | Primary identity | Supporting palette / signature |
|---|---|---|
| **Duck** (repository slug: `DAK`) | Boot Yellow `#FFD800` | Carbon, Chalk and Alloy; boot-deck plates and system-stage markers |
| **Reaper** | Solar Punch `#FFE600` | Black/white technical shell; flow lines and compiler/editor structure |
| **Pytyliki** | Signal Lime `#B6F36B` | Instrument Navy, Probe Teal, Warm Gauge and Caution Amber; calibrated measurement graphics |
| **OPlague** | Imperial Blue `#0A2463` | Charcoal, Cerulean, Alabaster and Strawberry Red; evidence-first inspection surfaces |
| **VentuSample** | Tape Amber `#FFB35C` | Press Burgundy, Cut Pink, Meter Teal and Sleeve Cream; crate/chop/print and waveform motifs |
| **Kaskad** | Forest Ink `#23483D` | Archive Ivory, Sage, Copper and Graphite; proof-cartography and research-book layouts |
| **SAM** | Queue Lime `#A5C65D` | Yard Green, Signal Paper, Gate Coral and Switch Teal; queue rails and policy-gate markers |
| **KUNGEN** | Kungen Violet `#3A2454` | Haze Grey, Porcelain White, Raven Black and limited Quiet Prism facets |

The listed product palettes come from the existing product identity documents and tokens. Keep their logos, original marks and signature artwork local to their owning product. Do not copy a vinyl disc, gauge, proof map, boot plate, queue gate or KUNGEN mark into another product.

For KUNGEN, keep the established Quiet Prism constraints: flat facets only, no continuous rainbow gradient, no text over prism facets, and a maximum 4% prism area per composition. For OPlague, keep evidence and dense inspection surfaces opaque; red and cerulean are not text-bearing fills. For VentuSample, audio meters and waveforms continue to represent audio data, not brand mood. For Kaskad, proof status and epistemic state remain explicit and cannot be represented by decoration alone. For SAM, the interface must not imply a successful merge before the GitHub host result is confirmed. For Duck, host-side shells must not be styled or described as proof of kernel-side functionality.

## 4. Shared foundations

### 4.1 Typography

Use role-based typography, not a 30-font catalogue in every application:

- Interface and navigation: **Inter**.
- Technical headings and dense engineering UI: **IBM Plex Sans**.
- Code, hashes, IDs, metrics and tabular values: **JetBrains Mono** or **IBM Plex Mono**.
- Long-form reading and research: **Literata** or the product's established readable serif.
- Platform fallback: system UI sans-serif and system monospace.

Use locally available/system fonts with fallbacks. Do not require a network font fetch or bundle font binaries merely to render the interface. Preserve script coverage for Latin, Cyrillic and product-required scripts. Decorative display faces belong only in short identity artwork, never in dense UI or sustained reading.

### 4.2 Geometry and layout

- Base unit: 4 px.
- Preferred spacing steps: 4, 8, 12, 16, 24, 32, 48 and 64 px.
- Common layout rhythm: 8 px.
- Control corner radius: 4 px; card: 8 px; large panel: 12 px. Product marks may keep their own geometry.
- Frequent desktop actions: 40–44 logical px high.
- Touch targets: 44 px minimum where practical; 48 dp preferred on touch-first surfaces.
- Web layouts: use a responsive grid with consistent page gutters and a readable maximum text width.
- Dense engineering tables may be compact, but row height, column labels and focus targets must remain usable.

### 4.3 Semantic roles

Components consume named semantic roles rather than inline hex values:

`page`, `surface`, `surfaceRaised`, `surfaceActive`, `text`, `textSecondary`, `textMuted`, `border`, `accent`, `onAccent`, `focus`, `selection`, `success`, `warning`, `danger` and `info`.

Status is always conveyed with a label and/or icon/shape as well as color. Status foregrounds are theme-specific: use the `noir` or `editorial` semantic status tokens against their matching surfaces so the same status remains legible in both modes. Product accents never replace status semantics. Measurements, code syntax, proof states, driver severity, queue eligibility and audio data retain their domain-defined color and meaning.

### 4.4 Interaction grammar

- Navigation names the user's destination and preserves context.
- Primary actions stay near the object or task they affect.
- Selected, focused, disabled, loading, stale, partial, failed and successful states are distinct.
- Dialogs explain consequences, provide an explicit primary action and cancellation, support Escape where safe and restore focus.
- Destructive actions state their scope and provide recovery where the data model supports it.
- Feedback reports only actions that actually completed; unknown or unavailable data is shown as unavailable, not inferred.
- Keyboard navigation is first-class; hover is never the only way to reveal information.

### 4.5 Motion and performance

Keep existing bounded motion budgets:

- Acknowledgement: 0–40 ms.
- Hover/focus: 80–140 ms.
- Pane transition: 160–240 ms.
- Context transition: 260–380 ms.

Honor reduced-motion preferences; remove spatial travel and cap retained fades at 80 ms. Eco mode suppresses nonessential refresh, blur, particles and ambient effects. No perpetual animation, flashing or decorative parallax in precision workflows. Presentation work must never enter real-time audio/DSP, benchmark, kernel, compiler, device-inspection, proof-validation or merge-policy execution paths.

## 5. Accessibility and quality gates

- Meet WCAG 2.2 AA contrast: 4.5:1 for normal text and 3:1 for large text and essential non-text control boundaries.
- Test keyboard-only navigation, visible focus, labels, focus order and focus restoration.
- Test 100%, 125%, 150% and 200% scaling; narrow viewports; localization expansion; and long strings.
- Do not use color, motion or hover as the only status or action cue.
- Test light and dark mode independently, including product accent overrides.
- Preserve high-contrast and reduced-motion operating-system preferences.
- Keep dense evidence, code, logs, formulas, waveforms and tables on stable surfaces with readable borders.

## 6. Documentation, websites and repository presentation

Editorial Minimal is the default for reading surfaces. Shared documentation should use:

- A predictable title, summary, status and scope.
- A short "what this is" section before implementation detail.
- Consistent heading hierarchy, link labels, callouts and tables.
- Explicit implementation status and qualification boundaries.
- The same icon, color and typography roles as product UI.
- Product-specific hero art without sharing one product's signature motif with another.

README files should lead with purpose, current maturity, supported entry points and evidence-backed status. Do not add ornamental badges that imply health, support or release availability without current evidence. Release pages should use consistent naming and asset layout while preserving product-local artwork.

## 7. Existing 2027 CSS concept

The existing [`ivhs-concept-2027.css`](ivhs-concept-2027.css) is retained as an early Total Noir visual prototype and reference for the shared black/white/yellow direction. It is not the final cross-product implementation.

Before production adoption:

- Replace broad selectors targeting generic names such as `.primary`, `.card`, `.status`, `.main` and `.nav` with product-scoped component classes or explicit token adapters.
- Remove assumptions that every surface is dark; map the stylesheet to both `noir` and `editorial` tokens.
- Restore distinct semantic status colors and labels; success, warning, danger and info must not collapse into neutral grey or yellow.
- Scope glass/blur to optional shell chrome, never precision data surfaces.
- Test the actual DOM and native widget hierarchy before applying selectors; a matching class name is not proof of matching behavior.
- Preserve the reduced-motion, forced-colors, keyboard-focus and small-viewport provisions, and verify them against real rendered surfaces.

Do not load this prototype globally across all repositories as a drop-in override.

## 8. Repository adoption contract

Reaper is the canonical source for the contract and token map:

- [Design contract](IVHS_UNIFIED_DESIGN_SYSTEM_2027.md)
- [Machine-readable tokens](ivhs-unified-design-tokens-2027.json)
- [Existing IVHS Triad 22 palette inventory](IVHS_COLOR_SYSTEM_V1.md)
- [Existing unified typography inventory](TYPOGRAPHY_SYSTEM_V1.md)
- [Early 2027 CSS concept](ivhs-concept-2027.css)

Each repository adopts the common semantic roles and geometry locally. A repository may generate or copy a versioned token snapshot for its own build, but it must record the source version and must not silently edit the canonical meaning of shared roles. Product skins are local overrides. Cross-repository token updates are reviewed as a coordinated change.

### Adoption sequence

1. Inventory the actual UI, website, docs and assets; record each surface and its owning framework.
2. Map current styles to semantic roles; preserve product palette and logo assets as a skin.
3. Apply shared typography, spacing, controls, navigation, focus and state behavior to the app shell.
4. Apply Noir or Editorial mode according to the task surface and user preference.
5. Update documentation and public project presentation.
6. Verify contrast, keyboard navigation, scaling, reduced motion, offline operation and product-specific data semantics.
7. Record screenshots and the exact surfaces changed. Do not claim portfolio-wide completion until every repository's acceptance evidence exists.

## 9. Change boundaries and precedence

When visual documents disagree, use this order:

1. Product truth, user safety, privacy, domain semantics and actual implementation evidence.
2. This 2027 shared contract for common foundations, semantic roles, component behavior and accessibility.
3. The owning product's current identity specification for its logo, brand palette and original graphic signature.
4. Older visual documents as historical references or migration notes.

A visual migration must not change a product's algorithms, API, data model, file formats, runtime guarantees, permissions or release claims. UI must not promise a capability that its connected backend does not provide.

## 10. Current rollout status

This change establishes the cross-repository design contract and machine-readable token map. It does **not** claim that all eight repository interfaces have already been restyled. Application-level adoption must be delivered and verified per repository and per real UI surface.
