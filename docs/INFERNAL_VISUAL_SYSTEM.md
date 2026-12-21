# Ivan-VHS Visual System — Infernal 2026

This contract translates the supplied 2026 visual-design and modern-CSS brief into implementation rules for every interface in this repository. It is technology-neutral: CSS guidance applies to browser surfaces; native applications implement equivalent semantics with their own toolkit. The product palette and domain language remain owned by each project.

## Design doctrine

1. **Power without noise.** Prioritize hierarchy, alignment, legibility and calm density. Prefer mineral dark surfaces, controlled highlights and restrained bioluminescent accents; do not turn every surface into a glow effect.
2. **Human craft, deliberately applied.** Texture, asymmetry, hand-drawn marks, naive illustration and local cultural motifs are optional authored accents—not random decoration and never a substitute for information hierarchy.
3. **Material depth is progressive.** Glass, translucency, grain, metal and paper may add depth. A fully opaque, legible surface is always the fallback. Blur and texture must not reduce text contrast or obscure controls.
4. **Project identity is invariant.** Keep each repository's canonical palette and brand. Cloud-white neutrals, dusty pastels, mineral colors and vivid signals are optional semantic variants, not permission to replace a project's palette globally.
5. **Data before atmosphere.** Telemetry overlays, coordinate grids, timestamps and surveillance-inspired framing belong only where technical evidence is the subject. Do not make ordinary workflows resemble a tracking system.
6. **Meaning is explicit.** Status, selection, errors and progress require text, shape or icon cues; color alone is insufficient.

## Semantic contract

- Use semantic roles: `page`, `surface`, `elevated`, `text`, `secondary`, `muted`, `brand`, `onBrand`, `border`, `focus`, `selection`, `success`, `warning`, `error`, `info`, `glass`.
- Keep brand colors project-specific. Derive hover, muted and translucent states from the canonical role rather than scattering unrelated literals.
- Use a 4 px spacing base and the scale 4, 8, 12, 16, 24, 32, 48 px. Use fluid sizing for responsive display typography; do not shrink body text to fit.
- Target at least 44 × 44 CSS px for touch targets where the platform permits. Preserve OS DPI scaling and text scaling.
- Use a sans-serif UI face, a distinct display face only where it adds hierarchy, and a legible monospace face for code and telemetry. Keep tabular figures for measurements and counters.

## Material and motion

- Glass is a layered surface, not a translucent text field. Use a clear border, sufficient opaque fallback and a backdrop-filter enhancement only inside feature support checks.
- Prefer `transform` and `opacity` for motion; avoid animating layout dimensions. Motion must communicate state, not run continuously for decoration.
- Default motion bands: 80–140 ms for direct feedback, 160–240 ms for panel changes, 260–380 ms for context changes. Reduced-motion preferences disable nonessential motion; Eco mode caps optional effects at 80 ms.
- Avoid flashing, strobing, random movement and perpetual ambient animation. Respect `prefers-reduced-motion` and the native OS equivalent.

## Browser CSS implementation

Use native CSS before adding JavaScript or a library for presentation-only behavior. Keep application state, domain logic and data validation out of CSS.

- Establish cascade order with `@layer reset, tokens, base, components, utilities;`. Components own their styles; utilities remain small and explicit.
- Use `@container` for component responsiveness and media queries for viewport-level composition. Use `:has()` for state-derived presentation when supported, with a usable fallback.
- Use `clamp()`, `min()`, `max()`, `round()`, `mod()`, `rem()`, `sin()`, `cos()` and `tan()` where they simplify a real layout or geometry calculation; avoid needless mathematical decoration.
- Keep hex/RGB fallback colors. Enhance with `oklch()`, relative colors and `color-mix()` inside `@supports`; validate contrast after every derived color change.
- Use native CSS nesting where supported. Keep independent `translate`, `rotate` and `scale` effects isolated when that improves composition.
- Use View Transitions, scroll-driven animations, Subgrid, Anchor Positioning and Popover as progressive enhancements. Their absence must not block navigation, focus, content or interaction.
- For scroll effects, use the Scroll-driven Animations timeline syntax (for example `animation-timeline: view()` or `scroll(root block)`); do not invent a CSS `scroll()` width function.
- Design tokens live in one canonical theme source per project. CSS variables are adapters, not a second competing source of truth.

## Native toolkit mapping

| Project | Native implementation |
|---|---|
| DAK | Mora CSS preview plus host-native Qt/Win32 surfaces; CSS must not become a runtime dependency of the native shell |
| Reaper | Tk/Win32 theme primitives, semantic palette validation and bounded motion |
| Pytyliki | C11/Win32 semantic colors, DPI-aware geometry, focus and UI-only accessibility helpers |
| OPlague | Tk/ttk semantic palette, accessible control sizing and restrained native backdrop |
| VentuSample | Qt Widgets palette, accessible defaults, native materials and bounded motion |
| Kaskad | Semantic HTML and progressive modern CSS; preserve mathematics-first editorial hierarchy |

## Acceptance checks

- Every active theme exposes the semantic roles required by its UI and passes WCAG AA text contrast (4.5:1 normal, 3:1 large); important focus indicators remain visible.
- No CSS-only feature becomes a required application capability. Feature checks and fallbacks are mandatory.
- Keyboard focus, labels, tab order, Escape behavior, responsive layout and reduced motion remain intact.
- No decorative effect may hide, delay or alter the meaning of scientific data, hardware telemetry or audio measurements.
- Native DSP, kernels, compilers and runtime execution paths never depend on CSS, browser APIs or UI animation code.

## Visual evolution profile: 1993–2026 (v1.1)

The system is a deliberate evolution of useful interface ideas, not a period costume. Each era contributes one durable capability; later eras improve the earlier one without erasing its strengths.

| Era | Visual contribution | Keep | Do not reproduce |
|---|---|---|---|
| 1993 — workstation / vector UI | explicit frames, dense status bars, coordinate grids, instrument-like diagrams, hard edges | stable geometry, visible state, precise labels | low-resolution-only layouts, tiny unreadable type, decorative chrome |
| 2003 — PDA / desktop utility | tactile command bars, folder tabs, bevel cues, stylus-friendly hit targets, compact information blocks | direct manipulation, clear pressed/selected states, local navigation | fixed 240×320 assumptions, tiny touch targets, mandatory stylus |
| 2016 — responsive / material UI | responsive grids, typographic hierarchy, consistent icon systems, meaningful elevation, progressive disclosure | reflow, simple navigation, strong hierarchy | anonymous card stacks and color-only status |
| 2026 — adaptive / accessible systems | semantic design tokens, variable density, keyboard and touch parity, high-DPI, reduced motion, data provenance | adaptive composition, accessibility, observable states, calm depth | perpetual animation, opaque glass, fabricated telemetry, one-size-fits-all branding |

### Shared visual grammar

- **Structure:** use a clear page frame, compact application identity, persistent context, navigable content, and a stable command area. Desktop surfaces may use a side rail; mobile surfaces use a bottom command bar or reachable action dock.
- **Geometry:** prefer square or modestly rounded data surfaces, clipped 45-degree corners for technical plates, and restrained 2003-style bevels only for controls with pressed states. Do not apply chamfers to every card.
- **Materials:** graphite, anodized metal, dark glass, paper and subtle grain are surface treatments. Keep an opaque fallback and never place texture beneath dense text or measurements.
- **Signals:** cyan communicates live connection or focus, amber communicates attention or energy, red is reserved for error/destructive/critical states, and green is reserved for validated/successful states. A label, icon or shape must accompany color.
- **Typography:** UI sans for navigation and copy, display face for product identity only, monospace with tabular numerals for code, measurements and event logs. Body copy must remain readable at OS text scaling.
- **Density:** offer compact, comfortable and touch-oriented arrangements where the host supports them. Density changes spacing and grouping, never hides a necessary label or action.
- **Motion:** acknowledgement 80–140 ms, pane transition 160–240 ms, context transition 260–380 ms. Reduced Motion removes nonessential spatial motion and keeps state changes immediate; never use strobing or screen shake.
- **Accessibility:** keyboard focus is always visible; touch targets aim for 44×44 CSS px; normal text targets 4.5:1 contrast; charts provide labels, units and a textual equivalent; reduced-motion and high-contrast modes override decorative treatments.

### Product profiles — preserve domain identity

| Repository / product | Dominant visual identity | Historical layers to apply | Restriction |
|---|---|---|---|
| DAK / DAK ANTHEM Mobile | graphite, titanium, Spectre cyan, Cable amber, olive signal | 2003 PDA controls + 1993 instrument geometry + 2026 adaptive shell | this profile belongs to the mobile product; do not rename or restyle the Mora desktop shell as DAK ANTHEM |
| Reaper | mineral graphite, lime brand, restrained violet semantic accent | 1993 flow diagrams + 2003 command affordances + 2026 semantic editor surfaces | source, AST, diagnostics and evidence must remain visually distinguishable |
| Pytyliki | silicon graphite, amber measurement signal, cool blue technical context | 1993 instrument panels + 2003 dense workstation + 2026 sourced telemetry | never imply live hardware data in an illustration |
| OPlague | slate, inspection cyan, amber caution, explicit error red | 2003 file-inspector clarity + 1993 evidence tables + 2026 accessibility | read-only boundaries must remain visible; no destructive-action theatre |
| VentuSample | warm graphite / paper, gold action, copper audio signal, mint focus | 2003 sampler tactility + 2016 responsive workflow + 2026 HiDPI native controls | do not recolor audio data or move animation into DSP/audio callbacks |
| Kaskad | Jade / Ruin / Obsidian, warm paper, restrained antique-gold evidence cues | 1993 mathematical plotting + 2003 reference tables + 2026 evidence navigation | preserve mathematical notation, proof status and source provenance; never militarize research surfaces |

### Asset production contract

- SVG files use a viewBox, intrinsic dimensions where practical, role="img", and linked title / desc nodes. A diagram describes what it actually represents.
- Keep text as text, preserve legibility at 100%, 150% and 200% scale, and avoid embedding essential labels only as raster artwork.
- Use product-owned colors and motifs; never copy franchise logos, characters, proprietary HUDs or screenshots.
- Diagrams, mockups and screenshots have explicit labels. A design illustration is not a live application capture.
- New graphics must be local, deterministic and free of remote font, image or script dependencies.


## Warm Atelier material profile (2026-12)

The cross-project Warm Atelier profile is specified in [WARM_ATELIER_VISUAL_SYSTEM_V1.md](WARM_ATELIER_VISUAL_SYSTEM_V1.md). It adds a shared warm-neutral material language—linen, champagne, espresso, cocoa and restrained clay/burgundy accents—without flattening product-specific identity or semantic status colors. Adopt it through each product's canonical theme source and native toolkit adapter; CSS is not a runtime dependency for native surfaces. The reference photograph informs material and color only, not literal background imagery.
