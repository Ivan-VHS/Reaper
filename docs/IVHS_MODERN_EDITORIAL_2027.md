# IVHS Modern Editorial — Portfolio Experience System 2027

**Status:** canonical cross-repository presentation and interaction contract. This document unifies visual language; it does not claim that every described capability is implemented.

## Design direction

Build one coherent product family through shared grid, typography, semantic tokens, interaction rules, accessibility and honest system states — not by forcing identical layouts onto different products. The direction is modern technical editorial: precise, calm, premium, typographically strong and deliberately low-noise.

Priorities: task clarity; preserved domain meaning and safety; consistent geometry; purposeful colour and motion; no ornament that competes with work. Use bento composition only when it improves scanning. Editors, timelines, evidence tables, mathematical readers and learning materials keep their natural layouts.

## Visual foundation

- **Colour:** use each repository's canonical semantic tokens. IVHS Triad 22 (black/graphite, white/ivory, restrained yellow) is the shared technical default. OPlague Imperial Blue / Charcoal / Alabaster, KUNGEN QUIET PRISM and SAM Commercial 66 remain approved product identity exceptions. Brand accents never overwrite data, waveform, measurement, proof or security semantics.
- **Semantic roles:** `page`, `surface`, `raised`, `text`, `secondary`, `muted`, `border`, `brand`, `onBrand`, `focus`, `selection`, `success`, `warning`, `error`, `info`.
- **Typography:** Inter for interface; IBM Plex Sans for technical/editorial hierarchy; JetBrains Mono or IBM Plex Mono for code and aligned data; Literata or PT Serif for sustained reading. Use installed fonts and platform fallbacks; never require runtime font downloads.
- **Type scale:** 12, 14, 16, 20, 24, 32 and 48 px, adapted for platform density and text scaling.
- **Geometry:** 4 px base unit; preferred spacing steps 4, 8, 12, 16, 24, 32 and 48 px; 8 px common rhythm; restrained 8/12/16 px corner-radius scale.
- **Targets:** 40–44 logical px for frequent desktop actions; 44 px touch targets where practical and 48 dp on touch-first surfaces.
- **Layout:** responsive 12-column desktop grid; a single primary column on narrow screens; compact collapsible navigation; one dominant work surface; optional context inspector.
- **Materials:** opaque panels for code, logs, formulas, evidence, waveforms and tables. Translucency is limited to optional shell chrome with an opaque fallback. No perpetual gradients, random reflections, animated grain or parallax in precision workflows.

## Interaction and states

Use one consistent control hierarchy and state grammar: normal, hover, pressed, selected, disabled, focus, warning and error. Icon-only controls need accessible names and tooltips. Dialogs state the consequence, primary action and cancel path; Escape and focus restoration behave predictably. Preserve search/filter context across navigation.

Empty, loading, partial, stale, unavailable, failed and successful states are distinct. Progress is shown only when measured. Never simulate telemetry, a running service, device status, compiler result, remote connection or completed operation. Destructive and system-changing operations state their exact scope and recovery path.

## Motion, accessibility and performance

| Interaction | Target |
|---|---:|
| Acknowledgement | 0–40 ms |
| Hover / focus | 80–140 ms |
| Pane transition | 160–240 ms |
| Context transition | 260–380 ms |

Respect Reduced Motion: remove spatial travel and cap retained fades at 80 ms. Eco/low-power modes suppress nonessential refresh, blur and ambient effects. Motion must never delay input, compiler, benchmark, kernel, audio or evidence processing.

Meet WCAG 2.2 AA: 4.5:1 normal text, 3:1 large text and essential non-text controls. Full keyboard operation, visible focus, logical focus order, accessible names and label/control associations are required. Test 100%, 125%, 150% and 200% scaling, narrow windows and localization expansion. Colour, motion and hover are never the sole state cue.

## Product adapters

| Product | Experience direction | Preserve |
|---|---|---|
| **Reaper** | Keyboard-first IDE and compiler workbench | Source clarity, diagnostics, language semantics and honest backend maturity |
| **Pytyliki** | Precision engineering and measurement lab | Units, provenance, bounded measurements and read-only defaults |
| **OPlague** | Evidence-led hardware inspection workbench | Device identity, operator approval, recovery and privilege boundaries |
| **VentuSample** | Professional audio production workstation | Timeline density, waveform semantics, transport clarity and audio-thread safety |
| **Duck** (repository `DAK`) | Native-first operating-system shell | Distinguish kernel, host desktop, browser shell and mobile PWA |
| **Kaskad** | Mathematical research publication and exact computation workspace | Notation, assumptions, claims, proof status and reproducible evidence |
| **SAM** | Merge and policy control plane | CI/review eligibility, risk, queue state and audit evidence |
| **KUNGEN** | Learning and editorial experience | KUNGEN QUIET PRISM identity and technical/educational hierarchy |

Potreby is a fully offline 1-v-1 fighting game. Do not add online multiplayer, matchmaking, servers or network-dependent game features. VentuSample is the portfolio's audio workstation; do not distribute audio modules across unrelated repositories.

## Naming and adoption

The operating system's only user-facing product name is **Duck**. The `DAK` repository slug and existing technical identifiers remain unchanged unless separately migrated with compatibility evidence. The programming language is always **Reaper**. Preserve Pytyliki, OPlague, VentuSample, Kaskad, SAM and KUNGEN exactly.

Adopt incrementally. A design document or mockup does not mark a screen complete. Each implementation change must preserve behavior and permissions, use semantic tokens, define all interactive states, pass accessibility and scaling checks, honor Reduced Motion, represent real system status and add functional tests where behavior changes. Product-local documents are adapters, not competing global rules.
