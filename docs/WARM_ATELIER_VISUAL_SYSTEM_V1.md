# Warm Atelier — shared visual language v1

**Status:** Cross-project visual contract / phased adoption  
**Reference:** User-supplied photograph, 2026-12-07  
**Scope:** Mora desktop and its application surfaces, Reaper Studio, Pytyliki workstation, OPlague workbench, VentuSample studio, Kaskad research site, and MEMENTO/RIFT presentation.

## 1. Visual direction

Translate the photograph's warm, quiet interior into interface materials: linen and champagne surfaces, espresso structure, cocoa secondary surfaces, restrained clay and burgundy accents, diffuse light, and low visual noise.

The photograph is a source for color, contrast, material and atmosphere only. Do not use the portrait, clothing or shop image as a wallpaper, logo, avatar or repeated decorative asset.

The interface should feel composed rather than ornamental:
- matte surfaces first; translucency only as a bounded enhancement;
- strong alignment, calm spacing and readable information groups;
- soft depth from restrained shadows and thin warm borders;
- burgundy for selected brand actions, not for every status;
- warm neutrals in both themes; no return to cold blue-black gradients or gold-on-black as the universal base.

## 2. Canonical palette

| Role | Light | Dark |
|---|---|---|
| Page | `#E5E7DD` | `#211A16` |
| Canvas | `#F4EFE7` | `#2D211B` |
| Shell | `#2D211B` | `#1E1713` |
| Surface | `#FBF8F1` | `#3B2C24` |
| Elevated | `#E1DAC8` | `#5C4539` |
| Primary text | `#2D211B` | `#F5EFE6` |
| Secondary text | `#5C4539` | `#E1DAC8` |
| Muted text | `#6E5A4E` | `#BFA690` |
| Brand / primary action | `#612D22` | `#D09A85` |
| Brand hover | `#7A4032` | `#E1B19A` |
| Secondary accent | `#A67D61` | `#B1947B` |
| Border | `#D7C5AC` | `#6D5649` |
| Selection | `#E8D4C8` | `#5C3B35` |
| Focus | `#612D22` | `#E1DAC8` |

Photo-derived reference swatches: espresso `#2D211B`, cocoa `#5C4539`, taupe `#B1947B`, sand `#BFA690`, clay `#A67D61`, champagne `#E1DAC8`, linen `#E5E7DD`, burgundy `#612D22`.

### Semantic status colors

Status colors retain their own meaning and must never be replaced by the brand accent:

| State | Light | Dark |
|---|---|---|
| Success / verified | `#376247` | `#95B69A` |
| Warning / partial | `#815C2E` | `#E2B67A` |
| Error / destructive | `#96382F` | `#D98176` |
| Information / analysis | `#355E70` | `#A6BFCA` |
| Secondary analysis | `#786579` | `#B1947B` |

Every state also carries a label, icon or shape. Color alone is never the only status channel.

## 3. Shared component grammar

- **Application frame:** modest 12–16 px window rounding, clear title/context area, persistent navigation, one dominant content surface and a stable command region.
- **Cards and panels:** 12 px default radius, 1 px warm-neutral border, soft shadow only where elevation clarifies hierarchy. Avoid nested cards without a real grouping need.
- **Controls:** 8 px radius, minimum 44 × 44 px interactive target where the platform permits; explicit hover, pressed, disabled and focus states.
- **Typography:** Inter or the native system sans for UI; Georgia or a native serif only for editorial/display headings; JetBrains Mono or a native monospace for source, identifiers, measurements and logs. Do not use display serif in dense controls.
- **Spacing:** 8 px layout grid with 4, 8, 12, 16, 24, 32, 40 and 48 px steps.
- **Materials:** use opaque fallbacks. Blur should remain modest (8 px target); avoid transparent text fields and high-saturation glass.
- **Motion:** 120 ms direct feedback, 180 ms panel transition, 240 ms context transition; reduce nonessential motion to zero when requested and cap optional Eco visuals at 80 ms.
- **Responsive behavior:** preserve task state while reflowing. Do not shrink body text or hide labels to fit; collapse secondary panels and use reachable mobile navigation.

## 4. Product profiles

| Product / surface | Warm Atelier application | Invariants |
|---|---|---|
| DAK / Mora | Linen canvas, espresso title bar, champagne navigation surfaces, burgundy primary action, quiet warm cards. Light theme is the desktop preview default; dark mode is espresso/cocoa. | Keep the shell local-first, preserve the existing app catalog and safe launch policy, and do not make CSS a dependency of the native shell. |
| Reaper Studio | Warm neutral editor chrome and calm project/navigation panels. Source, diagnostics, IR and terminal retain distinct high-contrast work surfaces. | Editor-first layout, compiler/runtime separation, truthful capability states, stable diagnostic colors and real evidence only. |
| Pytyliki | Espresso/silicon panels, clay action controls and champagne focus; measurement panels remain instrument-like and low-noise. | C11/Win32 DPI behavior, 44 px target preference, readable telemetry and existing accessibility helpers. |
| OPlague | Linen/espresso read-only inspection surfaces; restrained burgundy only for caution or explicit actions. | Inspection remains read-only; driver/package status and trust evidence are explicit. |
| VentuSample | Cocoa studio frame, warm neutral control groups, champagne highlights and dark waveform/editor wells. | Preserve waveform, phase, loudness and DSP color semantics; UI styling must not enter DSP paths. |
| Kaskad | Paper-like editorial atlas with espresso typography, clay/champagne navigation and restrained green mathematical verification states. | Preserve mathematical definitions, proof status, citations, notation and evidence hierarchy. |
| MEMENTO / RIFT | Warm paper workspace, quiet sticker surfaces, subtle priority cues and clear lifecycle labels. | Undo-first state handling, stable sticker identity, notification provenance and adaptive reflow remain unchanged. |
| Ynifed | Apply this vocabulary only to future exported or documented visual summaries. | No independent graphical shell was identified; do not invent one. |

Mora applications inherit the shared material and geometry tokens but retain their own domain-specific status colors, data density and workflow hierarchy.

## 5. Accessibility and quality gates

1. Normal text contrast is at least 4.5:1; large text and meaningful non-text controls meet their applicable contrast target.
2. Focus remains visible in both palettes and is not communicated by color alone.
3. Keyboard order, Escape behavior, labels, screen-reader names and OS text/DPI scaling are preserved.
4. Reduced Motion disables nonessential transitions; no flashing, screen shake or perpetual decorative pulse.
5. Data visualizations retain labels, units and textual equivalents. Do not recolor measured signal classes as decorative accents.
6. Theme values have one canonical source per project; toolkit/CSS adapters are derived from it rather than becoming competing sources.
7. Native kernels, compilers, runtimes and DSP never depend on CSS, browser APIs or visual effects.

## 6. Adoption and implementation boundary

The first adoption slice updates the shared Mora theme data, the DAK desktop preview, Pytyliki's existing Win32 theme constants, and the Kaskad editorial stylesheet. OPlague and VentuSample theme metadata is aligned, but their native Tk/Qt presentation adapters still require separate integration against the repositories' permitted language boundary. Reaper Studio receives an updated visual contract; this document does not claim that its native workbench has already been restyled. MEMENTO/RIFT currently contributes adaptive layout policy rather than a separately verified graphical client.

No new runtime, UI framework, font download dependency or programming language is introduced by this visual contract.
