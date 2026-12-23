# Ivan-VHS Portfolio Design Adoption v1

**Status:** active cross-project adoption map  
**Updated:** 2026-12-23  
**Scope:** portfolio presentation, product documentation, UI foundations and repository entry points  
**Authority:** [Portfolio Brand Standard](IVAN_VHS_PORTFOLIO_BRAND_STANDARD_V1.md), [IVHS Triad 22](../design-system/IVHS_COLOR_SYSTEM_V1.md), and [Unified Typography System](../design-system/TYPOGRAPHY_SYSTEM_V1.md).

This document connects the existing standards to the repositories currently available to the connected GitHub workspace. It is an adoption map, not a claim that every screen or asset has already been migrated.

## 1. The shared direction

Use **Modern Technical Editorial** as the common presentation language: precise composition, quiet surfaces, confident typography, disciplined spacing, fine borders, clear hierarchy and one deliberate accent. The parent portfolio frame follows **Imperial Noir & Glass**. Glass is restrained to navigation and transient chrome; editors, measurements, evidence, waveforms, logs and reading surfaces remain opaque and legible.

The common shell should feel current without looking like a template: strong product wordmarks, concise descriptors, clean grids, generous negative space, compact metadata and purposeful motion. Avoid generic cyberpunk gradients, constant glow, decorative noise, oversized empty dashboards and marketing claims unsupported by implementation.

## 2. What is shared

- **Portfolio presentation:** consistent hero framing, product title, concise purpose statement, maturity statement, current CI/release links and clear documentation navigation.
- **Layout rhythm:** 4 px base spacing; preferred steps 4, 8, 12, 16, 24, 32 and 48 px. Use the rhythm, not a rigid identical layout.
- **Typography:** use the shared typography roles where supported: a readable sans for interface/body, a distinct display face for short headings, and a highly legible monospace for code, IDs, paths and measurements. Keep reliable system fallbacks.
- **Semantic UI:** name roles rather than scattering literal colours: `page`, `surface`, `raised`, `text`, `secondary`, `muted`, `border`, `brand`, `focus`, `selection`, `success`, `warning`, `error` and `info`.
- **Interaction:** predictable navigation, task-first hierarchy, visible states, keyboard operation, clear empty/loading/stale/partial/error states and honest progress.
- **Accessibility:** target WCAG 2.2 AA contrast; show keyboard focus distinctly; do not use colour, hover or motion as the only state cue; support text scaling and reduced motion.
- **Motion and performance:** animate only to explain state or spatial continuity. Avoid perpetual motion and expensive blur/particles in precision workflows. Reduced-motion preferences take precedence.
- **Truthful status:** label implemented, partial, preview, policy-only, planned and unsupported capabilities accurately. A visual concept is not a shipped feature.

## 3. What must remain product-specific

The shared frame never overrides domain meaning, product-owned marks, established palettes, technical semantics or safety boundaries.

| Repository | Product surface | Preserve during visual adoption |
|---|---|---|
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Processor diagnostics and measurement workbench | Hardware evidence, units, benchmark meaning, host/platform boundaries and read-only defaults |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | Programming language and developer toolchain | Syntax meaning, diagnostics, compiler/runtime boundaries and editor-specific token colours |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | Device inventory and controlled driver workbench | Device identity, evidence provenance, privilege/approval gates and severity semantics |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | Audio and sample-generation workstation | Waveforms, spectral data, meters, DSP semantics, routing and audio-specific interaction density |
| [DAK repository](https://github.com/Ivan-VHS/DAK) | Kernel, platform and desktop surfaces | Boot/kernel states, permission boundaries, system diagnostics and the desktop's own theme contract |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | Mathematical and formal research | Claim/proof status, notation, research evidence and its established editorial accent |
| [SAM](https://github.com/Ivan-VHS/SAM) | Safe auto-merge and repository-fleet control plane | CI/review/merge states, fail-closed policy, audit evidence and explicit action scope |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | Karate school, curriculum and digital textbook | KUNGEN's violet/prism identity, Japanese terminology, curriculum hierarchy and safety progression |

A shared parent frame is not permission to recolour scientific series, audio waveforms, syntax tokens, security severity, merge outcomes or proof status. Keep product-specific accent palettes as documented local adapters.

## 4. README and repository-entry contract

Every root README should make these items easy to find:

1. A product-specific hero that follows the shared composition without copying another product's mark.
2. The exact product name and one factual sentence describing its current purpose.
3. CI, security and release badges only when the referenced workflow or asset exists.
4. A candid maturity/availability note.
5. The quickest supported build, install or first-run path.
6. Main capabilities, architecture, boundaries and verification commands.
7. Links to the local UI/UX, brand and contribution guides.

Keep technical content intact. Improve hierarchy and navigation; do not replace engineering evidence with promotional copy.

## 5. Implementation rules

- Prefer each repository's existing canonical token source. Where IVHS Triad 22 is adopted, consume its semantic roles; do not fork or casually redefine the palette.
- Keep local design adapters explicit and versioned. A local palette may extend the shared system without replacing its source of truth.
- Use opaque fallbacks for translucency and retain native platform conventions where they improve accessibility.
- Keep product code, domain state, security policy, persistence, DSP, compiler behavior and measurement logic independent from presentation.
- Do not rename repositories, packages, APIs, ABIs, commands, schemas or persisted identifiers for visual consistency.
- Do not claim implementation parity until the real UI surface, tests and supported platform builds have been checked.

## 6. Definition of done

A repository-level design change is ready when the affected surface has:

- a documented owner and canonical token source;
- clear normal, hover, pressed, selected, disabled, focus and error states;
- readable contrast in every supported theme;
- keyboard and accessible-name coverage;
- reduced-motion and high-DPI behavior;
- domain data and safety/status semantics preserved;
- a screenshot or UI test where the platform supports it;
- passing relevant tests and build checks;
- updated local documentation with implementation status stated honestly.

## 7. Current adoption boundary

The connected workspace exposed eight repositories listed above. The shared portfolio standard and some product-local UI/UX specifications already exist. This first pass links the entry points and records the common adoption contract; it does **not** claim that every visual surface has been changed or verified. Repositories not visible to this GitHub connection remain outside this pass.
