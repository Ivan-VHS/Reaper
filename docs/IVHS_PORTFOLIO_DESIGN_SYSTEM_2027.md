# IVHS Modern — Portfolio Design Standard 2027

**Status:** shared portfolio design contract and adoption guide.  
**Scope:** product interfaces, desktop applications, web/control-center surfaces, documentation, product graphics and release presentation across the Ivan-VHS portfolio.  
**Implementation note:** this standard defines the target grammar. A link to it is not evidence that every existing screen has already been migrated.

## 1. Direction

Build one recognizable product family: precise, calm, contemporary and technically credible. The visual language should feel intentionally designed rather than decorated.

The shared signature is a disciplined neutral foundation, confident typography, purposeful whitespace, crisp geometry, clear status communication and a restrained signal accent. Black, white and yellow remain the common portfolio visual anchor where the product has no approved local identity exception.

Modernization means reducing visual noise, clarifying hierarchy and making frequent actions obvious. It does not mean adding glass, gradients, animation, cards or dashboards to every surface.

## 2. Authority and precedence

When design sources disagree, apply this order:

1. Product semantics, user safety, privacy, data integrity, accessibility and verified implementation behavior.
2. The product's canonical identity, naming contract and approved local brand system.
3. This portfolio-wide interaction, layout and component grammar.
4. The repository's canonical semantic token source (IVHS Triad 22, Commercial 66 or an approved local palette).
5. Existing product-specific material and editorial treatments.

A product may have its own palette and artwork. It may not silently fork shared spacing, focus, keyboard behavior, control states, typography hierarchy or accessibility rules.

Do not change algorithms, measurement meaning, status severity, waveform/spectral meaning, syntax highlighting, mathematical plots or evidence records to satisfy a visual palette.

## 3. Shared visual foundation

### Color and theme

- Use semantic roles such as `page`, `surface`, `raised`, `text`, `muted`, `border`, `accent`, `focus`, `selected`, `success`, `warning` and `danger`.
- Use the repository's canonical palette. Do not copy raw hex values into individual components when a semantic token exists.
- Keep light and dark themes structurally equivalent: the same hierarchy, states and affordances must survive theme changes.
- Treat accent as a signal, not wallpaper. Large uninterrupted accent fills, random multicolor gradients and decorative glow are not default treatments.
- Every status must have a readable label or another non-color cue. Never make color the only carrier of meaning.
- Text on yellow uses a dark foreground. Do not use yellow for long body copy on white or ivory.

### Typography

Use the portfolio's UTS-30 typography contract where supported:

- Interface and navigation: Inter or IBM Plex Sans.
- Technical/editorial labels: IBM Plex Sans.
- Code, measurements, IDs and tabular values: JetBrains Mono or IBM Plex Mono.
- Long-form research reading may use an approved editorial serif.
- Product wordmarks and approved KUNGEN editorial typography remain brand assets, not general-purpose UI fonts.

Use a clear three-level hierarchy: page/title, section/subtitle and body/control text. Reserve uppercase tracking for short labels, metadata and instrument legends. Avoid all-caps paragraphs and over-wide display headlines.

### Geometry and spacing

- Use a 4 px base spacing scale: 4, 8, 12, 16, 24, 32 and 48 px.
- Use an 8 px rhythm for primary page layout.
- Prefer consistent corner families (4, 8, 12 and 16 px) within one product surface; avoid mixing unrelated radii.
- Use thin, deliberate borders and restrained elevation. A border, surface shift or spacing change should explain hierarchy.
- Keep dense technical data aligned and scannable. Do not turn every row into a floating card.
- Frequent desktop actions should target about 40–44 logical px; touch-first controls should be at least 44 px where practical.

## 4. Layout grammar

Every screen should answer three questions immediately: where am I, what can I do here, and what state is the system in?

Use the smallest layout that supports the task:

- **Workbench/editor:** compact navigation, one primary work canvas, contextual inspector and optional tools.
- **Dashboard/control center:** a clear status summary, prioritized work queue and drill-down details. Avoid decorative KPI tiles without a decision behind them.
- **Evidence/research reader:** stable reading surface, source/context panel and explicit provenance. Keep claims, measurements and caveats close together.
- **Audio workstation:** instrument-first canvas, direct parameter access and stable waveform/spectral surfaces. Do not obscure timing or signal details with translucent chrome.
- **Learning/editorial surface:** strong lesson hierarchy, readable long-form content, consistent instructional cards and a calm media frame.
- **Settings/dialogs:** grouped by user goal, concise labels, visible consequences and reversible choices where possible.

Navigation labels, actions and empty states should use the same vocabulary across related products. Keep primary navigation stable; place rare and advanced actions behind a clearly named secondary path.

## 5. Component and interaction contract

Share behavior even when native toolkits differ:

- Buttons have consistent primary, secondary, quiet, danger and disabled roles.
- Inputs have persistent labels, visible validation and non-color error messaging.
- Tables align numbers, units, dates and identifiers consistently; selection does not hide content.
- Tabs switch peer-level views; navigation moves between destinations.
- Dialogs are reserved for focused decisions. Do not use dialogs for ordinary navigation or long workflows.
- Loading, empty, success, warning and failure states explain what happened and what the user can do next.
- Destructive and privileged actions state the target and consequence before confirmation.
- Keyboard operation, visible focus, sensible tab order and accessible names are required for interactive controls.
- Pointer hover is an enhancement, never the only way to discover an action.

## 6. Motion and material

Motion should make cause and effect easier to understand:

- Use short, purposeful transitions, generally around 120–240 ms.
- Animate state changes, panel entry and direct manipulation; do not animate static decoration.
- Respect reduced-motion preferences and preserve a fully usable no-motion path.
- Translucency is optional shell chrome only. Reading, code, logs, evidence, tables, formulas, measurements and audio canvases use stable opaque surfaces.
- Blur and shadow must have an opaque fallback. Never simulate a feature that the host toolkit cannot actually provide.
- No perpetual grain, parallax, random reflections, chromatic aberration or pulsing borders in work and inspection flows.

## 7. Accessibility, density and responsiveness

- Preserve readable contrast in both themes and verify actual foreground/background pairs.
- Never communicate state through color alone.
- Maintain visible keyboard focus, logical focus order, scalable text and high-DPI behavior.
- Provide clear labels, tooltips where needed and non-pointer alternatives.
- Dense views may be compact, but must not become cramped or rely on tiny text.
- Reflow secondary navigation and inspectors before shrinking primary content.
- Prefer usable native controls over custom-painted replicas when the latter reduce accessibility or platform behavior.

## 8. Product identity adapters

The shared grammar is the family resemblance. These product identities remain intentionally distinct:

| Repository / product | Identity adapter | What stays product-specific |
|---|---|---|
| Pytyliki | IVHS black / white / yellow foundation; technical editorial hierarchy | Hardware evidence, processor metrics, measurement units and the Workbench's precise instrument language |
| Reaper | IVHS foundation; editor-first layout and code typography | Syntax, diagnostics, source maps, compiler/runtime states and language tooling |
| OPlague | Imperial Blue / Charcoal / Alabaster local identity | Device and driver evidence, explicit change planning and safety-state semantics |
| VentuSample | Dark tactile audio-workshop identity with its established warm red accent | Waveforms, spectral plots, rhythm, sound parameters and audio-export feedback |
| Duck OS (repository: DAK) | Mora desktop shell; black / white / yellow foundation | OS desktop, system navigation, application surfaces and hardware-aware controls. The user-visible OS name is **Duck**; the repository name and legacy technical identifiers are not product-display names. |
| Kaskad | IVHS foundation with restrained research/editorial presentation | Mathematical notation, proof status, research provenance and data-driven chart colors |
| SAM | Commercial 66 neutral foundation with Trust Blue product accent | Merge eligibility, review, CI, queue and safety states |
| Kungen | Quiet Prism: Violet / Grey / White / Raven Black | KUNGEN wordmark, point-field/prism grammar, dojo/editorial materials and instructional hierarchy |

A local identity exception changes the palette and approved artwork only. It does not create a different interaction system or waive contrast, keyboard, focus, reduced-motion or semantic-state requirements.

## 9. Brand and documentation consistency

- Use the approved product name and casing in titles, application chrome, release names and screenshots.
- Keep repository names, internal IDs, ABI symbols and compatibility paths distinct from user-visible product names.
- Use one logo lockup per surface and preserve its clear space and aspect ratio.
- Keep README hero art, badges, screenshots and release graphics within the product's approved identity adapter.
- Use the same vocabulary for the same action across UI, docs, CLI and release notes.
- Screenshots must represent real or explicitly labeled mock states; do not imply unavailable features are shipped.
- Design specifications describe target behavior. Implementation status must be established by code and tests, not by the existence of a design document.

## 10. Adoption gates

A surface is considered aligned only after its implementation is reviewed for:

1. Correct product name, logo and local identity adapter.
2. Semantic color tokens and readable light/dark states.
3. Consistent typography, spacing, geometry and hierarchy.
4. Shared interaction behavior and clear action/state language.
5. Keyboard, focus, contrast, reduced-motion and high-DPI behavior.
6. No loss of domain meaning, safety semantics, evidence or data fidelity.
7. Updated screenshots and documentation that match the actual implementation.
8. Relevant tests or manual verification evidence for the changed surface.

Adopt incrementally by surface. Do not perform a blind global search-and-replace across UI code, APIs, ABI, file paths, persisted settings or technical identifiers.

---

**Canonical relationship:** this document defines the portfolio-wide visual and interaction grammar. Existing palette, typography, local identity and product UX documents remain the detailed implementation authorities for their respective scope.
