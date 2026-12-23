# IVHS Unified Experience 2027

**Status:** normative portfolio-wide experience and visual-system contract  
**Owner:** Ivan-VHS design system  
**Applies to:** product UI, desktop applications, web surfaces, documentation, launchers, installers and operator workbenches  
**Implementation status:** this specification defines the target; it does not claim that every repository has already adopted every pattern.

## 1. Direction — Industrial Editorial / Quiet Signal

The portfolio should feel like one considered family of modern engineering products: editorial precision, purposeful density, calm surfaces and a sharp signal accent. The visual language is contemporary without chasing short-lived effects.

The shared direction is:

- strong typographic hierarchy and deliberate whitespace;
- a strict grid, fine borders and restrained surface depth;
- black, white and signal-yellow as the shared product-shell foundation;
- compact, legible data presentation with real units and clear provenance;
- motion that confirms an action rather than decorating the screen;
- product-specific layouts built from a common interaction grammar.

Avoid visual noise: stacked gradients, ornamental dashboards, giant rounded cards, permanent glow, fake glass blur, gratuitous particles, excessive pills, decorative counters and animation that competes with work. Do not add a visual effect unless it improves hierarchy, feedback or orientation.

## 2. Brand architecture

**Ivan-VHS** is the portfolio identity. Every product keeps its own name, purpose, domain language and release boundary. A shared design system is not permission to rename products or make their screens identical.

Use the canonical product spellings from [Product Naming Standard](PRODUCT_NAMING_STANDARD.md). The operating system's user-facing name is **Duck**; the GitHub repository slug `DAK` remains a stable repository locator and is not a display name. **Mora** is the Duck desktop shell. **Reaper** is the programming language and toolchain.

Use a shared shell for common navigation, controls, dialogs, focus, status and feedback. Preserve product identity in the work surface, editorial voice and domain-specific content. A Kaskad proof ledger should not look like an audio mixer; a Reaper editor should not become a generic card dashboard.

## 3. Color foundation

The canonical source is [IVHS Triad 22](../design-system/IVHS_COLOR_SYSTEM_V1.md) and its machine-readable token map. Components must consume semantic roles, not invent local hex values.

| Semantic role | Dark direction | Light direction |
|---|---|---|
| page | Obsidian Ink `#050505` | Bright Ivory `#FCFBF7` |
| surface | Carbon Signal `#141414` | Pure Chalk `#FFFFFF` |
| raised | Asphalt Core `#1F1F1F` | Alabaster Card `#F2F2F0` |
| text | Pure Chalk `#FFFFFF` | Pitch Black `#0A0A0A` |
| secondary | Sandstone Cream `#F5EED6` | Iron Fog `#4A4A4A` |
| border | Graphite Slate `#2E2E2E` | Silver Hairline `#D4D4D4` |
| brand/action | Solar Punch `#FFE600` | Solar Punch `#FFE600` |
| warning | Amber Hazard `#FFC400` | Amber Hazard `#FFC400` |

Yellow is a focused action and selection signal, not a body-text color. Put dark ink on yellow. Do not communicate status through color alone. Preserve semantic data colors for waveforms, spectra, charts, syntax, hardware facts, proof states and security severity.

Product-owned identity colors remain valid as a bounded secondary layer where already established and meaningful. In particular, keep KUNGEN's own identity in its brand and learning materials; shared navigation and common controls still follow the portfolio interaction and accessibility contract. Never recolor evidence or data to make a screen look more branded.

## 4. Typography

The canonical family register is [UTS-30](../design-system/TYPOGRAPHY_SYSTEM_V1.md). Use families by semantic role:

- **Inter** — common interface, navigation and controls.
- **IBM Plex Sans** — technical labels, dense engineering surfaces and inspection UI.
- **Source Sans 3** — documentation and sustained interface reading.
- **JetBrains Mono / IBM Plex Mono** — code, identifiers, logs, parameters and tabular values.
- **Literata / PT Serif** — long-form research and editorial reading where appropriate.
- Display and handwritten faces are restricted to short identity artwork; never use them for controls, status, forms or dense content.

Prefer a host-installed font and the documented fallback chain. Do not add font binaries without license and script-coverage review. Do not fetch fonts from a CDN or require a network connection to render the interface. Ukrainian and other supported scripts must retain complete glyph coverage and readable fallbacks.

## 5. Geometry, density and surfaces

Use a 4 px base unit. Preferred spacing steps are 4, 8, 12, 16, 24, 32 and 48 px. Use the 8 px rhythm for primary page composition and smaller steps for dense controls.

Recommended shared shape tokens:

| Token | Value | Use |
|---|---:|---|
| radius-small | 6 px | inputs, compact buttons, small tags |
| radius-medium | 10 px | standard controls and panels |
| radius-large | 14 px | dialogs and substantial panels |
| radius-feature | 18 px | one prominent shell surface, used sparingly |
| border-width | 1 px | standard separators and outlines |

Prefer flat or single-level raised surfaces. Use shadows only to communicate real elevation. Keep text, code, logs, waveforms, evidence, formulas and dense tables on stable opaque canvases; translucency is optional shell chrome and must have an opaque fallback.

Provide compact, comfortable and touch-friendly density where the product needs them. Frequent desktop actions should target 40–44 logical px; touch actions should target at least 44 px where practical, and 48 dp for touch-first surfaces. Do not shrink controls merely to fit a crowded layout: simplify or reflow the content.

## 6. Layout and navigation grammar

A product screen should make these elements clear where relevant:

1. **Identity and context:** product, workspace/object, connection or session state when real.
2. **Primary work surface:** the task the user came to complete.
3. **Context inspector:** selected-object details, source, units, permissions or provenance.
4. **Action row:** only actions relevant to the current object and state.
5. **Navigation and search:** predictable location, scoped search or command entry.
6. **Feedback and status:** actual completion, partial result, stale data, error or required approval.

Do not force every product into a fixed six-pane layout. Editors stay editor-first; audio workstations stay transport/timeline/mixer-first; evidence tools stay source-and-inspection-first; research products preserve readable long-form content; learning products prioritize curriculum and practice navigation.

Navigation labels should be plain and specific. Use the same labels for the same action across products. Keep command palettes, keyboard shortcuts, menu placement, dialog behavior and focus restoration consistent where the host platform permits it.

## 7. Shared component contract

Implement or map product components to these semantic families:

- **Buttons:** primary, secondary, quiet, destructive and icon-only; each has hover, pressed, disabled and visible-focus states.
- **Fields:** explicit labels, units, helper/error text, keyboard operation and validation before submission.
- **Tabs and navigation:** visible active state, stable order and keyboard traversal.
- **Tables and lists:** aligned values, clear row focus, sortable columns only when sorting is real, and an empty state that explains the next step.
- **Dialogs:** clear consequence, one primary action, a visible cancel path, safe Escape behavior and focus restoration.
- **Notifications:** concise result, no invented success, and a route to inspect a failure when useful.
- **Loading and progress:** distinguish idle, queued, running, cancelling, completed, partial, stale and failed. Show a percentage only when the underlying operation provides a meaningful denominator.
- **Permission and destructive actions:** state scope, identity, consequence and recovery path before execution.

Do not ship a decorative control that looks actionable but does nothing. If an operation is unavailable, represent it as unavailable and explain why.

## 8. Motion and responsive behavior

Use motion for acknowledgement and spatial continuity, not atmosphere. Suggested ranges:

- hover and focus: 80–140 ms;
- small state acknowledgement: 100–180 ms;
- pane or dialog transition: 160–240 ms;
- larger context transition: 260–380 ms.

Respect reduced-motion settings: remove spatial movement and keep only brief state changes when necessary. Never use flashing, perpetual animation or parallax in precision workflows.

Test narrow windows, localization expansion and 100%, 125%, 150% and 200% scaling. Layouts should reflow instead of clipping controls or hiding essential status. Native desktop behavior should respect platform conventions for keyboard, window management, DPI and accessibility.

## 9. Accessibility and trust

Target WCAG 2.2 AA for supported web surfaces: 4.5:1 for normal text and 3:1 for large text and essential non-text boundaries. Native interfaces must apply equivalent contrast and operability checks.

Every primary workflow must support keyboard operation, visible focus, meaningful accessible names, logical focus order, text scaling and a non-color status cue. Test high contrast and reduced motion. Do not make hover the only way to discover an action.

Trust is part of the visual system: display real timestamps, units, source and freshness where relevant. Never invent telemetry, completion, capabilities, approvals, device state or release readiness. A mockup, specification or catalogue item is not an implemented feature.

## 10. Product profiles

| Product | Primary visual/workflow profile | Must remain distinct |
|---|---|---|
| **Duck / Mora** | System shell, application catalogue, settings and native service status | Kernel, host shell, browser/PWA and services are separate execution layers |
| **Reaper** | Editor-first developer workbench, source, diagnostics, build and debug | Language semantics and compiler services remain the source of truth |
| **Pytyliki** | Hardware diagnostics, bounded measurements and evidence reports | Measurements retain units, limits, provenance and repeatability boundaries |
| **OPlague** | Device graph, package evidence, change plans and recovery | Inspection is non-mutating; privileged lifecycle actions require approval |
| **VentuSample** | Dark production workspace, timeline, sampler, routing, meters and print queue | All audio/DSP ownership stays in VentuSample; waveform and spectral colors keep their meaning |
| **Kaskad** | Research reading, exact notation, claim ledger and proof/evidence records | Proof status is distinct from conjecture and finite computation |
| **Ynifed** | Decision archive, federation records and contract tooling | Decisions, schemas and proof/compiler experiments retain separate execution states |
| **MEMENTO** | Local-first task and context workspace | Record provenance, workspace state and persistence boundaries remain explicit |
| **SAM / Gatehouse** | Operational queue, eligibility reasons, source freshness and decision receipts | A requested auto-merge is not a completed merge |
| **KUNGEN** | Curriculum, lesson and practice-oriented editorial learning surface | Preserve its authored brand identity and distinguish tradition, sourced history and original method |

The same interaction rules do not erase domain semantics. No audio engine belongs outside VentuSample; no OS capability is inferred from a host preview; no mathematical proof status is inferred from a passing software test.

## 11. Engineering and implementation boundaries

- Prefer each repository's existing native stack. Do not introduce a new framework solely for visual convergence.
- Shared tokens and documentation may be referenced across repositories; private source imports and undocumented runtime coupling are not a design-system strategy.
- Keep presentation code out of audio callbacks, kernel/driver workers, compiler semantics, merge-policy evaluation and mathematical verification paths.
- Do not add remote services, telemetry, CDN assets or network dependencies to make a local-first product appear modern.
- Preserve public APIs, command IDs, file formats, schemas, diagnostic codes and persisted values. A visual refresh is not authorization for destructive renames or data migrations.
- Keep accessibility, security, privacy and product behavior above decorative styling in the precedence order.

## 12. Adoption and acceptance

Adopt this contract incrementally:

1. **Foundation:** link the canonical standard; map existing colors and typography to semantic tokens; remove contradictory display names.
2. **Shell:** align navigation, common actions, dialogs, status and focus behavior.
3. **Work surfaces:** refine each product's primary task layout without flattening its domain.
4. **Quality:** verify contrast, keyboard use, reduced motion, scaling, localization, empty/error states and real completion feedback.
5. **Evidence:** update screenshots and implementation notes only after the changed interface is actually built and inspected.

A repository may claim adoption only for the surfaces reviewed and tested. Record each surface as `specified`, `implemented`, `tested`, `integrated` or `release-verified`; do not collapse these states into a generic "done".

### Review checklist

- [ ] Canonical product spelling and repository locator are not confused.
- [ ] Shared semantic tokens are used instead of duplicate inline palette values.
- [ ] Typography follows semantic roles and has script-safe fallbacks.
- [ ] Main task, context and next action are obvious.
- [ ] Loading, empty, stale, partial, failed and success states are distinct and truthful.
- [ ] Keyboard, focus, contrast, scaling and reduced-motion behavior are verified.
- [ ] Domain data, safety meanings and evidence are not recolored or obscured.
- [ ] Existing tests/builds pass and the UI has been inspected on the declared target.
