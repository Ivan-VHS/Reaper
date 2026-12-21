# Reaper — Identity Profile

## Product truth
Reaper is a **flow-first programming language, semantic core and multi-surface compiler toolchain**. It composes ordered transformations, typed contracts and explicit effect boundaries. Canonical source files use `.rpr`; the Ukrainian KA source profile uses `.ka` while sharing canonical language semantics.

## Visual identity: Flow Foundry
- **Metaphor:** a language foundry where source expressions are shaped into typed flow, checked, then handed to a target backend.
- **Palette:** Ink Violet `#1B1425`; Paper `#F3E5C8`; Fired Clay `#B6583F`; Compiler Blue `#6A7DE4`; Token Gold `#E7B84B`.
- **Geometry:** continuous ribbons, syntax brackets, interlocking stages, deliberate cuts between semantic boundaries.
- **Typography:** geometric grotesk for product headings; monospaced faces for tokens, diagnostics, code and IR names.
- **Graphic signature:** the `::` composition glyph rendered as a two-stage flow joint. Never use another repository's motifs or colors.

## Verified product map
- **Language signature:** `::` composes transformations in order; `.rpr` is the canonical source extension; `.ka` is the Ukrainian source profile.
- **Documented compiler model:** Source → Tokens → Syntax → Resolved Model → Typed FlowIR → Verified Lowering → Target Artifact. This is the architecture model, not a claim that every backend is complete.
- **Repository areas present:** `language/`, `include/`, `src/`, `backend/`, `freestanding/`, `stdlib/`, `targets/`, `tests/`, `conformance/`, `examples/`, `applications/`, `frameworks/`, `studio/`, `tools/`.
- **Named navigation/tool surfaces:** `reaper_desktop.py` (Reaper Studio), `scripts/verify-all.sh`, `applications/README.md`, `frameworks/catalog.rpr`.
- **Workflow files present:** `ci.yml`, `desktop-build.yml`, `codeql.yml`, `c-github-language-gate.yml`, `native-polyglot-conformance.yml` under `.github/workflows/`.

## Accuracy boundaries
- The diagram shows the documented compiler model and repository surfaces, not a claim that all language constructs or targets are implemented.
- Workflow files are inventory, not current pass/fail results.
- No test count, coverage percentage or backend-completion percentage is asserted.
- The README describes version-tagged Windows Studio packaging; this profile does not assert a currently published release.

## Asset isolation
All Reaper visual assets use this Flow Foundry identity. Do not reuse the composition-ribbon artwork, violet/ivory palette or syntax glyphs elsewhere.

## Evidence reviewed
`README.md`, `LANGUAGE.md`, `ARCHITECTURE.md`, `CONTROL_CENTER.md`, repository tree on `main`, and the listed workflow paths. Default branch: `main`.
