# IVHS Unified Visual System 2027 Implementation Plan

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox syntax for tracking.

**Goal:** Establish one cross-repository visual contract that combines Neo-Industrial construction, Total Noir and Editorial Minimal presentation modes, and product-local brand skins.

**Architecture:** Reaper is the canonical source for the contract and machine-readable tokens. Product repositories adopt semantic roles locally and preserve their own identity palette and signature artwork. Shared foundations do not require a shared UI framework or runtime dependency.

**Tech Stack:** Markdown documentation, JSON design tokens, repository-native UI stacks, existing per-repository validation commands.

**Spec:** `design-system/IVHS_UNIFIED_DESIGN_SYSTEM_2027.md`

## Global Constraints

- The 4 px base unit and 8 px common rhythm are canonical.
- Noir and Editorial are presentation modes; Neo-Industrial is the shared component construction grammar.
- Product skins may override brand accents and signature art, but not semantic status, contrast, keyboard focus, spacing, typography roles or reduced-motion behavior.
- Remote font loading and bundled font files are not required.
- Domain behavior, product APIs, runtime guarantees and offline behavior must not change during visual migration.
- A documented pattern is not an implementation-status claim.

## Review Focus

- Product accent colors used as body text on insufficient-contrast surfaces.
- Status conveyed by color alone without labels or shape.
- High-density engineering data obscured by blur, glass or decorative effects.
- UI styling accidentally coupled to real-time audio, benchmark, kernel, compiler, proof or merge-policy execution.
- Offline products becoming dependent on remote fonts, assets or services.

---

### Task 1: Canonical design contract

**Files:**
- Create: `design-system/IVHS_UNIFIED_DESIGN_SYSTEM_2027.md`

**Interfaces:**
- Produces the normative shared component, accessibility, motion and product-skin contract.

- [ ] Write the design contract with goals, non-goals, all three combined directions, common foundations, product skins, adoption sequence and precedence.
- [ ] Verify every listed product palette against its current identity source.
- [ ] Verify all statements distinguish design intent from implemented capability.
- [ ] Commit the document on a feature branch.

### Task 2: Machine-readable tokens

**Files:**
- Create: `design-system/ivhs-unified-design-tokens-2027.json`

**Interfaces:**
- Consumes the semantic decisions in Task 1.
- Produces versioned tokens for Noir, Editorial, shared status, geometry, typography, motion and eight product skins.

- [ ] Encode tokens as valid JSON with stable semantic role names.
- [ ] Parse the file with `python -m json.tool design-system/ivhs-unified-design-tokens-2027.json`.
- [ ] Check text and focus pairings against the WCAG 2.2 AA thresholds in the specification.
- [ ] Confirm product overrides cannot replace semantic status or domain-data meaning.
- [ ] Commit the token file.

### Task 3: Repository discoverability

**Files:**
- Modify: `README.md`

**Interfaces:**
- References the canonical contract and machine-readable token file created in Tasks 1–2.

- [ ] Replace the old shared-visual-system pointer with links to the 2027 contract and token map while retaining the IVHS Triad 22 palette as a source inventory.
- [ ] Verify both relative links resolve on the feature branch.
- [ ] Commit the README update.

### Task 4: Cross-repository adoption

**Files:**
- Follow-up implementation work in the eight product repositories listed in the canonical contract.

**Interfaces:**
- Consumes the versioned token roles and product skins from Tasks 1–2.
- Each product keeps its existing framework, logo, supported behavior and domain-specific data semantics.

- [ ] Inventory actual app, website, docs and release surfaces repository by repository.
- [ ] Map existing styles to semantic roles before editing visual code.
- [ ] Apply common navigation, typography, spacing, control, focus and state grammar.
- [ ] Add Noir and Editorial mode selection only where the owning product surface supports it.
- [ ] Add product-skin overrides without copying another product's signature artwork.
- [ ] Run each repository's native build, tests, accessibility checks and supported platform smoke tests.
- [ ] Record screenshots and changed surfaces; do not report portfolio-wide completion until every adoption item has evidence.
