# Kaskad Chromatic Harmony adoption — Reaper

**Status:** repository-specific integration profile v1.0.0  
**Canonical theory:** [Kaskad Chromatic Harmony v1](https://github.com/Ivan-VHS/Kaskad/blob/main/docs/KASKAD_CHROMATIC_HARMONY_THEORY_V1.md)  
**Machine profile:** [kaskad-chromatic-adapter.v1.json](../design-system/kaskad-chromatic-adapter.v1.json)

## Scope and palette ownership

Reaper language IDE, editor, compiler/IR inspector, debugger, diagnostics and Studio shell. The existing existing Reaper UI theme and semantic editor-token providers remains the token authority. IVHS Triad 22 is the shared base contract; this adapter adds perceptual geometry, hue relations, contrast checks and constrained palette optimization without silently replacing local product tokens.

## Semantic role bindings

- **page:** Studio theme page.
- **surface:** editor/tool-pane surfaces.
- **text:** source/editor foreground tokens.
- **brand:** Studio brand/action token.
- **focus:** keyboard focus token.
- **status:** compiler, debugger and diagnostic roles.

## Non-recolorable domain information

- Preserve syntax token categories and lexical meaning.
- Preserve diagnostic severity, stable codes, source spans and execution state.
- Preserve IR/compiler output, numeric telemetry and user source text.
- Preserve public APIs and Tk/Win32 host behavior.
- Keep status meaning paired with text, icon, shape or pattern.
- Treat hue as undefined when OKLab chroma C ≤ 0.0001; do not force neutral colors onto a hue circle.
- Verify actual foreground/background contrast: 4.5:1 normal text and 3:1 large text.
- KCH's weighted score is a context-specific decision aid, not an objective proof of beauty.

## Forge Shells adaptation

OBSIDIAN_MONOLITH suits editor-first workspace; CRYO_ATLAS suits compiler/debugger panes. AMBER_FURNACE is not an error-state theme.

Selected archetypes: OBSIDIAN_MONOLITH, CRYO_ATLAS. The uploaded source marks its Reaper/.ka syntax as reconstructed; it is a design sketch until checked against the reference runtime. Fault/busy/calm states must come from the real domain provider, never from load percentage alone.

Glass budget: No blur in editor text, terminal, diagnostics or debugger data; opaque fallback.

## Acceptance checks

Run the Reaper hue-adapter conformance example, existing visual-system tests, theme parity and accessible editor/diagnostic contrast.

The JSON profile is the machine-readable adapter contract. Canonical equations and model definitions remain owned by Kaskad; this repository owns its role mapping, local token source and domain-specific regression checks.
