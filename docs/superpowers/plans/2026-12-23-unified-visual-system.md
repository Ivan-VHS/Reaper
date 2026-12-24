# IVHS Unified Visual System 2027 Implementation Plan

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox syntax for tracking.

**Goal:** Establish one cross-repository visual contract that combines Neo-Industrial construction, Total Noir and Editorial Minimal presentation modes, and product-local brand skins.

**Architecture:** Reaper is the canonical source for the contract and machine-readable tokens. Product repositories adopt semantic roles locally and preserve their own identity palette and signature artwork. The existing `ivhs-concept-2027.css` is a dark-mode prototype, not a safe global override; it must be scoped and mapped to the token system before production adoption.

**Tech Stack:** Markdown documentation, JSON design tokens, CSS token adapters where applicable, repository-native UI stacks and existing per-repository validation commands.

**Spec:** `design-system/IVHS_UNIFIED_DESIGN_SYSTEM_2027.md`

## Global Constraints

- The 4 px base unit and 8 px common rhythm are canonical.
- Noir and Editorial are presentation modes; Neo-Industrial is the shared component construction grammar.
- Product skins may override brand accents and signature art, but not semantic status, contrast, keyboard focus, spacing, typography roles or reduced-motion behavior.
- Remote font loading and bundled font files are not required.
- Domain behavior, product APIs, runtime guarantees and offline behavior must not change during visual migration.
- Broad CSS selectors must be scoped before application to a product.
- A documented pattern is not an implementation-status claim.

## Review Focus

- Product accent colors used as body text on insufficient-contrast surfaces.
- Status conveyed by color alone or collapsed into a brand color.
- Broad selectors changing components that happen to share generic class names.
- High-density engineering data obscured by blur, glass or decorative effects.
- UI styling accidentally coupled to real-time audio, benchmark, kernel, compiler, proof or merge-policy execution.

---

### Task 1: Canonical design contract

**Files:**
- Create: `design-system/IVHS_UNIFIED_DESIGN_SYSTEM_2027.md`

**Interfaces:**
- Produces the normative shared component, accessibility, motion and product-skin contract.
- Explicitly classifies `ivhs-concept-2027.css` as a prototype pending scoped adoption.

- [ ] Write the contract with goals, non-goals, the three combined directions, shared foundations, product skins, CSS prototype migration guardrails and precedence.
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
- [ ] Parse with `python -m json.tool design-system/ivhs-unified-design-tokens-2027.json`.
- [ ] Check text and focus pairings against the WCAG 2.2 AA thresholds in the specification.
- [ ] Confirm product overrides cannot replace semantic status or domain-data meaning.
- [ ] Commit the token file.

### Task 3: Repository discoverability

**Files:**
- Modify: `README.md`

**Interfaces:**
- References the canonical contract, token file, existing palette inventory and prototype.

- [ ] Link the README to the 2027 contract and token map.
- [ ] Retain the IVHS Triad 22 palette as a source inventory and keep its existing validator reference.
- [ ] Verify the new relative links resolve on the feature branch.
- [ ] Commit the README update.

### Task 4: Cross-repository adoption

**Files:**
- Follow-up implementation work in the eight product repositories listed in the canonical contract.

**Interfaces:**
- Consumes the versioned token roles and product skins from Tasks 1–2.
- Each product keeps its existing framework, logo, supported behavior and domain-specific data semantics.

- [ ] Inventory actual app, website, docs and release surfaces repository by repository.
- [ ] Map existing styles to semantic roles before editing visual code.
- [ ] Scope prototype CSS selectors and create product-specific adapters; do not load the prototype globally.
- [ ] Apply common navigation, typography, spacing, control, focus and state grammar.
- [ ] Add Noir and Editorial mode selection only where the owning product surface supports it.
- [ ] Add product-skin overrides without copying another product's signature artwork.
- [ ] Run each repository's native build, tests, accessibility checks and supported platform smoke tests.
- [ ] Record screenshots and changed surfaces; do not report portfolio-wide completion until every adoption item has evidence.
