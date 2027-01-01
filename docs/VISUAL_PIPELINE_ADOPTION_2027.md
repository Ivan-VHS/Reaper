# Visual Pipeline Adoption — Reaper

**Role:** typed authoring language, compiler diagnostics and declarative render contracts.

## Adopted work

- Add typed records for material parameters, texture slots, light sources, render-graph passes, post-process stages, quality tiers and asset provenance.
- Define explicit units and color spaces: sRGB albedo input, linear-light calculations, display-referred output, normalized roughness/metalness/AO, pixel coordinates versus world coordinates.
- Represent pass dependencies as a directed acyclic graph; validate missing resources, read/write hazards, unsupported features and cycles before backend lowering.
- Add deterministic seed declarations for procedural materials and animation; keep presentation randomness separate from simulation authority.
- Provide shader validation diagnostics for unbounded loops, uninitialized resources, invalid bindings, out-of-range parameters, unsafe file access and backend feature mismatch.
- Model graceful fallback as explicit policy, not silent feature substitution.

## Acceptance gates

1. A material or pass schema has a versioned ABI and round-trip tests.
2. Invalid graphs fail closed with stable diagnostic codes and source ranges.
3. Backend capability checks are performed before compilation or runtime selection.
4. Source builds remain independent from any optional GPU SDK unless the selected target needs it.
5. Render passes cannot mutate authoritative gameplay state.

## Ownership

Reaper owns language-level contracts, diagnostics and build-time validation. DAK/HopeYouRise own renderer implementations; Potreby owns game-specific art and stage data.
