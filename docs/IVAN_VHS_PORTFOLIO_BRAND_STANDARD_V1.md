# Ivan-VHS Portfolio Brand Standard v1

**Identity:** IVAN-VHS / IMPERIAL NOIR & GLASS  
**Status:** active portfolio-wide visual and editorial standard  
**Scope:** GitHub presentation, product documentation, visual assets, UI shells and cross-repository identity  
**Owner:** Ivan-VHS

## 1. Brand character

Ivan-VHS is an independent engineering portfolio: authored systems, purposeful tools and research presented with precision. Its visual character is **Imperial Noir & Glass** — dark architectural surfaces, warm chalk typography, disciplined geometry and one restrained gold signal.

The brand should feel deliberate, tactile and technically candid: closer to a carefully mastered instrument panel or an archival control room than a generic cyberpunk dashboard.

**Core traits:** independent · precise · composed · evidence-led · monolithic in presentation, modular in responsibility.

**Editorial formula:** Think broadly. Change narrowly. Verify completely.

## 2. Parent identity and product identities

The parent identity unifies presentation, not product semantics.

- The portfolio shell uses near-black, graphite, chalk-white and the gold signal.
- Every repository keeps its exact product name, domain language, technical boundaries and native implementation idioms.
- Product-specific marks and documented accent colours remain valid sub-brand elements. KUNGEN keeps its violet identity; Kaskad keeps its research accent; Reaper keeps its language/semantic accents. These accents never replace the shared portfolio frame.
- Domain data is never recoloured merely to satisfy branding. Preserve scientific series, audio waveforms, syntax tokens, warning states and accessibility conventions.
- Use **DAK** as the operating-system product name in brand-facing material. Use **Reaper** with this exact spelling and capitalization.

The parent mark must not impersonate a product mark. Pair the product wordmark with the portfolio signature rather than merging their geometry.

## 3. Colour system

### Portfolio shell

| Semantic role | Value | Use |
|---|---|---|
| Obsidian | `#050505` | Main dark canvas |
| Carbon | `#101010` | Primary opaque surface |
| Graphite | `#181818` | Raised panel and card |
| Warm chalk | `#F5F2E9` | Primary text on dark |
| Signal gold | `#FFD700` | Portfolio mark, thin frame, focused action |
| Ash | `#A6A6A6` | Secondary metadata |
| Hairline | `#FFFFFF` at 10–16% opacity | Quiet borders and grid |

Gold is a signal, not a background. Keep it scarce: rules, active markers, key focus and small labels. Never use gold for long body copy on a light background. Text on gold is dark.

### Product UI

Inside application interfaces, continue to use the repository's canonical semantic tokens (including IVHS Triad 22 where adopted). The portfolio-shell gold is a brand trim, not a new application status colour. Existing warning, error, success and information semantics must remain distinguishable by label, icon or shape as well as colour.

## 4. Materials, geometry and VHS language

- Prefer solid near-black surfaces, graphite elevation and fine neutral edges.
- Use glass/translucency only for transient shell chrome, command/context bars and non-critical inspectors. Provide an opaque fallback.
- Keep editors, terminals, diffs, diagnostics, evidence tables, waveform canvases and primary reading surfaces opaque and legible.
- Use a quiet 8/16/32 px grid, precise alignment, strong horizontal rhythm and generous negative space around the main subject.
- The VHS reference is carried by restrained signal details: timecode, frame/tape marks, a tracking line, scanline texture at very low opacity and deliberate cut geometry.
- Avoid noisy glitch overlays, RGB splitting, heavy bloom, random static, gratuitous neon, fake scan damage and decorative distortion that harms readability.
- Avoid horror props and threat imagery as shortcuts for technical names. The identity is engineered, not theatrical.

## 5. Typography and information hierarchy

| Layer | Preferred family | Application |
|---|---|---|
| Product/UI | Inter, Segoe UI, Arial | Navigation, body, controls |
| Display | Space Grotesk, Inter | Large headings and short statements |
| Technical | JetBrains Mono, Cascadia Code, Consolas | Code, IDs, versions, timings, paths and evidence |
| Long-form reading | Inter or the platform's accessible sans-serif | Documentation and help |

Use short, high-contrast headings, readable body widths, aligned metadata and tabular numerals for measurements. Do not depend on custom fonts being installed; always provide robust system fallbacks.

## 6. GitHub presentation standard

A repository README should lead with:

1. A repository-specific hero in the portfolio visual language.
2. The exact product name and a factual one-sentence purpose.
3. Current CI/release/security badges, only when their targets exist.
4. A clear maturity and scope statement.
5. The quickest supported installation or first-run path.
6. Capabilities, architecture and implementation boundaries.
7. Build, test and verification commands that exist today.
8. Security/trust boundaries, documentation, contribution and license links.

Keep the project's technical content intact. Reorder for clarity; do not replace real documentation with promotional copy. Avoid duplicate introductory banners and empty marketing claims. Distinguish implemented, partial, experimental, simulated and planned capabilities.

### README hero asset contract

- Use a self-contained SVG, nominally 1200 × 320, with accessible `title` and `desc`.
- The portfolio frame uses Obsidian/Carbon/Graphite, chalk text and a thin gold signal.
- Include the project-specific name and descriptor. Use a domain-specific accent only as a secondary mark.
- The VHS motif is subtle and must not obscure text.
- Do not embed external network resources, raster screenshots masquerading as product UI, or unverified claims.

## 7. Interface design rules

- Dark-first is the portfolio default, not a reason to remove a usable light theme.
- Use clear surface levels and restrained borders instead of constant shadows.
- Reserve gold for a single primary action or active plane at a time.
- Every interactive control has visible hover, pressed, disabled and keyboard-focus states.
- Respect reduced-motion preferences. Motion communicates state or spatial continuity, not decoration.
- Maintain contrast and touch target sizes appropriate to the platform.
- Use native platform conventions where they improve accessibility, focus behavior or user expectation.
- Do not force every repository into one dashboard layout. Product information architecture follows the work being done.

## 8. Voice and claim discipline

Write in a direct, compact and human engineering voice. Prefer concrete verbs, exact commands, named boundaries and verifiable outcomes. Avoid inflated adjectives, fake certainty, filler slogans and anthropomorphic claims.

Every public capability statement must answer: what exists, where it runs, what it does, what it does not do, and which test or source demonstrates it. A design concept is not an implementation; a passing fixture is not full parity; a successful build proves only the targets and cases that actually ran.

## 9. Scope and acceptance

This standard governs the portfolio-facing design layer. It does not authorize:
- changing language grammar, APIs, ABIs, file formats or runtime behavior for visual consistency;
- rewriting scientific/audio/security data palettes;
- removing product-specific identity or accessibility behaviour;
- changing licenses, repository visibility, branch protection, required checks or release policy as part of a rebrand;
- claiming a project or feature is complete without implementation evidence.

A branding change is accepted when:
- the product name, hierarchy and project-specific accent remain correct;
- the portfolio frame is consistent across README hero and visual documentation;
- typography, contrast, focus and reduced-motion rules remain accessible;
- links, SVG structure and repository-local paths resolve;
- the original build/test/security contracts are unchanged.

## 10. Canonical references

- [Reaper brand identity](BRAND_IDENTITY_V1.md) — Reaper's product identity and the origin of the Imperial Noir & Glass portfolio layer.
- [IVHS Triad 22 colour system](../design-system/IVHS_COLOR_SYSTEM_V1.md) — semantic UI tokens where adopted.
- [Ivan-VHS code style](IVAN_VHS_CODE_STYLE.md) — engineering readability and verification discipline.

This document is the parent portfolio visual/editorial reference. Product-specific brand guides remain authoritative for their own marks and domain accents.
