# Visual Identity Renewal — Reaper

> Status: **Design foundation / proposal**. This document establishes a repository-specific visual direction; it does not claim that application surfaces, screenshots, or all historical assets have already been migrated.

## Purpose

Give Reaper a recognizable visual language grounded in the repository's actual product responsibilities, technical architecture, user workflows, and documented implementation boundaries. This identity is intentionally distinct from sibling repositories.

## Identity direction

**Flow Foundry** — a language workshop where syntax, typed flow and compiler transformations are visible. Visual motifs: directional composition lines, structured syntax blocks, node-to-node flow, diagnostic rails and editor-grade density.

## Visual principles

1. **Ownable silhouette.** Establish a distinctive hero composition, mark geometry, icon family and layout rhythm that can be recognized without reading the repository name.
2. **Product-first color.** Define a repository-specific accent palette with accessible semantic roles. The Ivan-VHS black / white / yellow family may remain as a subtle parent signature, but it must not flatten all products into one appearance.
3. **Legible typography.** Use a deliberate display / interface / technical hierarchy, robust fallbacks and readable line lengths. Code, formulas, measurements and status labels must remain highly legible.
4. **Real product imagery.** Prefer original diagrams and screenshots of implemented behavior. Label conceptual mockups as concepts and never portray an unimplemented feature as live.
5. **Useful motion.** Motion communicates state change, focus, hierarchy and causality. Respect reduced-motion preferences; never add decorative animation that obscures work.
6. **Accessible by construction.** Keyboard operation, focus visibility, scalable type, contrast, non-color status cues and localization are mandatory.
7. **Consistent but not cloned.** Share engineering standards, not a single visual skin. Components may be reimplemented natively for each platform.

## Full visual coverage

Audit and renew, where present: repository avatar and social preview; README hero and diagrams; SVG/PNG assets; product landing pages; desktop and mobile shells; workbench panels; icons; empty/loading/error/permission/offline states; charts and tables; forms; onboarding; settings; documentation figures; CLI output and help typography; release pages and screenshots; examples and tutorials; localization layouts; motion and accessibility guidance.

## Historical and archival works

Inventory every current and historical artifact, including archived branches, tags, releases, old UI concepts, obsolete screenshots and research documents. Classify each as:
- **Keep** — historically or technically valuable; preserve with provenance.
- **Reframe** — valuable concept, but needs updated explanation or a new presentation.
- **Replace in active surfaces** — outdated visual treatment or misleading product UX; preserve the original in Git history and, where useful, an archive index.
- **Retire from active navigation** — superseded or out-of-scope material; do not erase historical evidence.

Do not rewrite Git history or delete source material merely to make the repository look new.

## Implementation contract

- Create a token set for color, type, spacing, radius, elevation, motion and focus.
- Produce original vector identity assets and product diagrams; no direct reuse of reference artwork.
- Build a component inventory for each actual surface and map it to existing implementations.
- Replace the README hero and public-facing documentation only after factual claims are checked.
- Update UI implementations incrementally, keeping platform-specific accessibility behavior.
- Add visual regression fixtures or snapshot checks where the project already has a supported test path.
- Run the repository's available tests and builds; record what was and was not verified.
- Keep changes on `design/flow-foundry-identity` and submit for review. Do not merge automatically.

## Acceptance checklist

- [ ] Unique logo/mark, hero composition and social preview.
- [ ] Repository-specific token package and typography specification.
- [ ] Complete screen/component/state inventory.
- [ ] Fresh, truthful screenshots for implemented workflows.
- [ ] Documentation and localization visual review.
- [ ] Keyboard, contrast, scaling and reduced-motion checks.
- [ ] Historical/archival inventory with keep/reframe/replace/retire decisions.
- [ ] Build and tests pass for affected application surfaces.
- [ ] Every remaining conceptual or unsupported feature is visibly labelled.
