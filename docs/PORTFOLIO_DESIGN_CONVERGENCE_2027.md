# Ivan-VHS Portfolio Design Convergence 2027

**Status:** normative portfolio-level design and presentation contract  
**Scope:** product identity, interface grammar, typography, visual tokens, documentation entry points and modernization acceptance  
**Compatibility:** presentation convergence only; no implicit API, ABI, package, path, protocol or runtime migration

> **Design principle:** one coherent portfolio, distinct product personalities. Shared quality rules should make the products feel related; they must not make every product look like the same generic dashboard.

## 1. What is being unified

The portfolio uses one shared quality bar:

- clear product identity and task-first hierarchy;
- predictable navigation, search, selection, focus and command patterns;
- consistent spacing, typography roles, component states and accessible interaction;
- honest implementation, release and progress indicators;
- reusable semantic tokens with platform-native adapters;
- a consistent documentation and visual-evidence structure.

The portfolio does **not** use one universal screen layout, one forced palette, one framework or one application architecture. An editor remains an editor; a device evidence workbench remains an evidence workbench; research remains readable research; an audio workstation remains a production surface; a learning system remains editorial and instructional.

## 2. Source-of-truth precedence

When visual references or documents disagree, use this order:

1. Product semantics, safety boundaries, accessibility, data contracts and verified implementation.
2. The product's own canonical identity profile and documented domain-specific visualization rules.
3. This shared interaction and presentation contract.
4. Shared semantic color and typography tokens.
5. Optional atmosphere treatments, illustration and decorative effects.

Canonical portfolio references:

- [Product naming standard](PRODUCT_NAMING_STANDARD.md) — exact product spellings and compatibility policy.
- [IVHS Triad 22 color system](../design-system/IVHS_COLOR_SYSTEM_V1.md) — shared black / white / yellow semantic palette where adopted.
- [UTS-30 typography system](../design-system/TYPOGRAPHY_SYSTEM_V1.md) — interface, editorial, display and monospaced type roles.
- [Pytyliki unified UI/UX contract](https://github.com/Ivan-VHS/Pytyliki/blob/main/docs/UTKA_UNIFIED_UI_UX_2026.md) — detailed interaction, accessibility, motion and UX-pattern reference.
- Each repository's `docs/visual-atlas/IDENTITY.md` — product-specific identity, asset ownership and implementation boundaries.

The documents above remain the detailed sources for their respective subjects. This convergence document is the portfolio entry point and precedence layer, not a replacement copy of every specification.

## 3. Shared visual language

The default portfolio direction is **Quiet Technical Editorial**: restrained, precise, contemporary and highly legible.

- Strong typographic hierarchy; short, confident headings and descriptive body copy.
- Clear grid alignment and deliberate negative space.
- Fine borders and purposeful surface elevation instead of stacks of ornamental cards.
- One focused accent per product surface; reserve attention colors for real actions and states.
- Stable, opaque work surfaces for code, logs, evidence, numbers, formulas, waveforms and user content.
- Gradients, blur, glass, glow, particles and parallax are optional atmosphere only. They must never reduce contrast, legibility, responsiveness or performance.
- Prefer a strong composition and meaningful information density over extra chrome or decorative metrics.

### 3.1 Geometry and spacing

Use a 4 px base unit. Preferred spacing steps are 4, 8, 12, 16, 24, 32 and 48 px. Keep repeated controls, panels and baselines aligned. Use the product's native layout idioms rather than forcing every desktop, web and mobile surface into the same component tree.

Frequent desktop actions should normally provide 40–44 logical px targets. Touch-first actions should aim for at least 44 px, with 48 dp preferred where the platform uses density-independent units. Dense data rows may be smaller only when keyboard access and legibility remain intact.

### 3.2 Color

Use semantic roles such as `page`, `surface`, `raised`, `text`, `secondary`, `muted`, `border`, `brand`, `onBrand`, `focus`, `selection`, `success`, `warning`, `error` and `info`.

- Use IVHS Triad 22 for the shared black / white / yellow technical shell where the product has adopted it.
- Preserve registered product palettes where they are part of the product identity. Do not repaint Reaper, OPlague or KUNGEN to imitate another product.
- Yellow is a focused action or selection signal, not a long-form text color. Text on yellow uses dark ink.
- Status is always communicated by text plus color, icon, shape or pattern. Color alone is never sufficient.
- Measured values, scientific plots, waveform colors, syntax meaning, proof status, security severity and imported media retain their domain semantics.

### 3.3 Typography

Use UTS-30 as the family catalog and semantic role map.

- **Inter** (with script-safe platform fallback) for navigation, controls and general interface copy.
- **Source Sans 3** or the platform-safe fallback for sustained documentation and body copy.
- **JetBrains Mono** / **IBM Plex Mono** for code, identifiers, diagnostics, logs and tabular values.
- **Literata** / **PT Serif** where long-form research reading benefits from an editorial serif.
- Display and handwritten families are reserved for short brand or editorial accents. They do not enter forms, navigation, tables, diagnostics or dense operational text.

Do not add a thirty-first family, bundle fonts without license and glyph verification, or introduce a runtime CDN font dependency.

## 4. Shared interaction grammar

Every application should make five things easy to understand: **where am I, what am I working on, what is selected, what can I do next, and what just happened?**

1. **Product/workspace context:** identity, current workspace or object, scoped search/command entry and genuine session state.
2. **Primary work surface:** the largest area, focused on the task the product actually performs.
3. **Context inspector:** facts, provenance, units, status, validation and help for the selected object.
4. **Contextual actions:** a short action row close to the object it changes; destructive actions disclose scope and consequence.
5. **Secondary navigation:** collapsible tools, filters and navigation that preserve useful context.

Use progressive disclosure for advanced controls. Preserve search queries and selection when navigation allows. Provide clear empty, loading, partial, stale, failed, success and disabled states. Never simulate a backend result, telemetry value, test pass, device action or completed operation.

Dialogs need a clear title, a concrete consequence, a primary action, a cancel path, safe Escape behavior and focus restoration. Local feedback may appear immediately, but completion is announced only after the operation actually succeeds.

## 5. Accessibility, motion and performance

- Target WCAG 2.2 AA contrast: at least 4.5:1 for normal text and 3:1 for large text and essential non-text controls.
- Support full keyboard operation, visible focus, meaningful accessible names, correct label/control associations and logical focus restoration.
- Verify 100%, 125%, 150% and 200% scaling, narrow windows, localization expansion and keyboard-only workflows.
- Respect OS high-contrast, text-scaling and reduced-motion preferences. Hover, color and motion are never the only state cue.
- Motion budget: acknowledgement 0–40 ms; hover/focus 80–140 ms; pane transition 160–240 ms; context transition 260–380 ms. Reduced Motion removes spatial movement and caps retained fades at 80 ms.
- No perpetual decorative animation, flashing, auto-scrolling or parallax in precision workflows.
- Presentation code must not enter DSP, benchmark, driver inspection, kernel, compiler, merge-policy, proof-validation or other domain-critical worker paths.

## 6. Product identity adapters

The shared grammar is applied through each product's own identity profile. These identities are not interchangeable:

| Product | Visual and interaction direction | Preserve |
|---|---|---|
| **Duck** (repository slug: `DAK`) | Mora desktop; restrained black / white / yellow technical shell where adopted | The OS product is named **Duck**. `DAK` is a repository and legacy technical identifier, never the visible OS name. |
| **Reaper** | Flow Foundry; flow ribbons, syntax geometry and its own documented palette | Reaper remains the programming language and toolchain. |
| **Pytyliki** | Imperial Noir technical instrument and diagnostic workbench | Measurements, units, host provenance and read-only boundaries remain neutral and exact. |
| **OPlague** | Imperial Blue / Charcoal / Alabaster evidence workbench | Inspection is distinct from approval-gated system-changing operations. |
| **VentuSample** | Creative audio workstation and deterministic sample-production surface | Audio production, playback, DSP and plug-in work stay owned by VentuSample. |
| **Kaskad** | Editorial research and mathematical reading surface | Definitions, assumptions, proofs, counterexamples and computational evidence stay distinguishable. |
| **SAM** | Gatehouse control plane; Commercial 66 with Trust Blue identity accent | Queue eligibility, review, policy and safety states remain explicit and evidence-backed. |
| **KUNGEN** | Quiet Prism; Violet / Grey / White / Raven Black | Its martial-arts method, terminology and brand hierarchy remain product-owned. |

A product identity may evolve through its own versioned specification. Do not borrow another product's logo, palette, illustration, terminology or hero artwork to make the portfolio appear uniform.

## 7. Naming and product boundaries

- The operating system's only user-facing product name is **Duck**. The GitHub repository remains `Ivan-VHS/DAK`; this technical locator is not the product name.
- **Reaper** is the programming language and toolchain. Keep this exact spelling.
- **Mora** is the Duck desktop shell.
- **Potreby** is a fully offline 1-v-1 fighting game. Do not add online multiplayer, matchmaking, servers or network-dependent game features unless explicitly requested.
- Audio modules and audio-production functionality belong in **VentuSample**, not in unrelated repositories.
- Preserve established repository paths, ABI symbols, file formats, command IDs, package names and schema keys until a separately reviewed, versioned migration is completed.

## 8. Documentation and release presentation

Each root README is the product landing page. Keep its first screen concise and useful:

1. Product name and one-sentence purpose.
2. Product-owned hero visual and visual-atlas entry.
3. Current CI / security / release indicators that link to their actual sources.
4. A short capability map with honest limits.
5. Quick start and the exact supported build / test commands.
6. Links to architecture, implementation status, security, contribution and release documentation.
7. A visible link to this portfolio convergence contract.

Use the same status vocabulary across repositories: **implemented**, **tested**, **partial**, **experimental**, **planned** and **unsupported**. A badge, hero graphic, design mock-up or configured workflow is not evidence of runtime availability or a passing check. State the date when publishing time-sensitive release availability.

## 9. Adoption and acceptance

Apply this contract in reviewable slices:

- **P0 — identity and navigation:** exact names, working README entry points, consistent visual-atlas links and no contradictory product labels.
- **P1 — design tokens:** semantic color and typography roles; eliminate duplicated literal values in touched components.
- **P2 — interaction parity:** navigation, focus, keyboard behavior, action feedback, empty/error/loading states and responsive density.
- **P3 — product finish:** high-DPI, localization, reduced motion, contrast, startup performance and product-specific visual review.

A slice is complete only when its repository provides the changed files, relevant tests or build evidence, and screenshots or a reproducible inspection path for visual work. This document does not claim that any unreviewed screen has already been migrated.

---

**Portfolio rule:** unify the system behind the products; protect the character and truth of each product.
