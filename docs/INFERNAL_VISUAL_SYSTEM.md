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
