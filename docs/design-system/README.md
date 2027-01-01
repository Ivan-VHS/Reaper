# IVHS Design System — Portfolio Index

**Status:** shared design-system entrypoint and adoption contract, 2026.  
**Scope:** visual identity, UI composition, typography, interaction and accessibility across the Ivan-VHS product portfolio.

The goal is one coherent product family: recognizable structure and quality across applications, without flattening their different jobs into one generic interface.

## Shared visual language

- [Sovereign Maximalism Constitution](SOVEREIGN_MAXIMALISM_CONSTITUTION_V1.md): art direction and visual asset fidelity across the product family. It raises the standard for material definition, depth, anatomy, composition and editorial finish without overriding semantic tokens, accessibility, runtime truth or product identity.
- [IVHS Triad 22 — shared color system](IVHS_COLOR_SYSTEM_V1.md) and [machine-readable palette](ivhs-color-system-v1.json): black, white and signal yellow form the common visual foundation. Use semantic roles rather than one-off hex values.
- [Native application tokens](native-application-2026.tokens.json): spacing, surfaces, radii, motion, typography fallbacks, icon geometry, accessibility and rendering guidance.
- [Unified typography — UTS-30](TYPOGRAPHY_SYSTEM_V1.md), [font register](typography-v1.json), [CSS](typography-v1.css) and [Qt stylesheet](typography-v1.qss): one controlled type vocabulary for interface, editorial and code surfaces.
- [Future Luminous Functionalism](FUTURE_LUMINOUS_FUNCTIONALISM_V1.md) and [material layer](future-luminous-functionalism-v1.css): depth and tactile treatment without decorative noise.
- [Responsive layout contract](ui-resolution-layout-v2.json) and [CSS primitives](ui-resolution-layout-v2.css): fluid layouts and deliberate behavior across screen sizes.

## Composition rules

1. Limit a viewport to **three visible elevation levels**: foundation, work surface and overlay/control layer.
2. Keep one clear primary action per work area; group secondary actions by context.
3. Use the product's registered accent sparingly. For products on the IVHS Triad, reserve Solar Punch for primary actions, selected states and key emphasis; never use yellow as long-form body text on white.
4. Build depth from restrained borders, contact shadows and subtle achromatic highlights. Avoid heavy blur, neon glow, decorative screws and fake hardware.
5. Use grids and spacing from the local layout tokens. At 16:9 / 4K and narrow window sizes, reflow content rather than clip actions or shrink text.
6. Give every interactive control clear default, hover, pressed, selected, disabled and keyboard-focus states.
7. Keep charts, timelines, waveforms, diagnostics and meters truthful: preserve labels, units, thresholds, color semantics and provenance.

## Shared component grammar

Applications should use the same interaction grammar where the platform allows it:

- **Pytyliki:** diagnostics, hardware evidence and operator workbench.
- **Reaper:** language tooling, compiler surfaces and Reaper Studio.
- **OPlague:** device inventory, driver evidence and controlled lifecycle operations; retain its scoped product identity.
- **VentuSample:** audio workstation and deterministic sample generation; preserve audio-domain colors and its product theme.
- **DAK:** operating-system foundation with the Mora desktop shell; keep host-side and kernel capabilities clearly distinguished.
- **Kaskad:** mathematical research, proof records and the K3 positional system.
- **SAM:** merge orchestration and audit queues; keep terminal and log surfaces text-first.
- **Kungen:** Shotokan learning and editorial training records; preserve the KUNGEN visual identity.

These are shared patterns, not a mandate to make every product use the same screen layout.

## Accessibility and performance

- Preserve keyboard operation, logical focus order, accessible names and visible focus in both themes.
- Respect reduced-motion and high-contrast settings. Motion should confirm a state change, not decorate idle UI.
- For touch-operated surfaces, aim for at least 44 CSS px interactive targets.
- Check contrast at actual text size and surface combination; pair status colors with text or shape.
- Avoid expensive always-on blur, animated backgrounds and unnecessary polling. Visual polish must not increase idle CPU/GPU load or delay tool launch.
- Keep data, code, safety and system boundaries more prominent than ornamental styling.

The design-review workflow runs this check for pull requests. Update the palette JSON, its validator and the documented semantic contract together; do not silently fork shared tokens.

## Ivan-VHS portfolio binding

This repository's product-specific authoring and interface profile is recorded in [ivan-vhs-project-profile.v1.json](ivan-vhs-project-profile.v1.json). It binds the shared Ivan-VHS visual and engineering grammar to this product's own runtime stack, domain vocabulary, accessibility rules and maturity boundaries.

The registered product palette remains authoritative. When present, [product-palette.v2.json](product-palette.v2.json) is the source of product surface and accent values. Shared signal yellow is a semantic cue, not a replacement accent. Do not recolor diagnostics, proofs, telemetry, waveforms or source media.

This file is an integration contract, not evidence that every legacy screen has been migrated. Production adoption requires a native adapter, owning-module tests and host verification.
