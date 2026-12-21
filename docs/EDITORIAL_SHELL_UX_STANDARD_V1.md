# Editorial Shell UX Standard v1

**Scope:** graphical application shells and their responsive surfaces across the Ivan-VHS ecosystem.  
**Reference:** the user-supplied three-column video-platform screenshot, interpreted as a structural interaction reference only. Product branding, logos, content, and exact screen composition are not copied.

## 1. Shared interaction grammar

Use the following reusable composition where it supports the actual task:

1. **Persistent context bar:** application identity, current workspace, global search/command entry, notifications or operation queue when implemented, and account/session context when available.
2. **Primary work surface:** the main task owns the largest area. It may be an editor, device inventory, sample-generation workspace, research article, or desktop canvas—not automatically a media player.
3. **Context cards:** compact cards hold provenance, selected-item details, status, help, and secondary metadata. Keep critical task content out of decorative cards.
4. **Action row:** a small set of labelled, task-specific actions placed close to the object they affect. Icon-only actions require accessible names and tooltips.
5. **Filter and view strip:** horizontal chips or tabs switch real categories, scopes, or views. Selected state must be visible without relying on colour alone.
6. **Optional floating preview:** use only when it preserves continuity with a real open item or operation. It must be dismissible, movable where appropriate, and must not cover primary controls.
7. **Responsive reflow:** wide screens may use three zones; medium screens collapse the inspector or navigation; narrow screens use one primary column and a drawer, bottom bar, or sheet. Do not shrink text or hit targets to imitate a desktop screenshot.

The composition is a vocabulary, not a mandatory template. Remove any region that does not serve the product.

## 2. Visual foundation

Use a calm, warm, material-led surface system: linen and ivory backgrounds; espresso and cocoa structure; sand and champagne raised surfaces; restrained clay or burgundy accents; soft diffuse depth; matte materials; and low visual noise.

Suggested shared anchors:
- Espresso: `#2D211B`
- Cocoa: `#5C4539`
- Linen: `#F5F0E8`
- Ivory: `#FFF9F1`
- Sand: `#E9E0D3`
- Warm muted text: `#C4A98A`
- Champagne edge: `#D8C0A0`
- Clay signal: `#A65F4C`
- Burgundy signal: `#7A3E47`

These are shared material anchors, not a mandate to replace product colours. Each repository keeps its established semantic signals and brand constraints. Apply warm tones primarily to chrome, navigation, backgrounds, cards, and framing; preserve domain-specific colours for data, diagnostics, selection, and status.

Use opaque surfaces for code, logs, measurements, waveforms, research formulas, and tables. Blur and transparency are optional enhancements for transient shell chrome only, with a solid fallback.

## 3. Interaction and accessibility contract

- Maintain an 8 px rhythm with a 4 px base scale; use consistent spacing, alignment, and restrained radii.
- Keep frequent controls at least 44 logical px high; use 48 dp for touch-first Android surfaces.
- Provide a visible keyboard focus ring of at least 2 px. Focus must be distinct from hover and selection.
- Meet WCAG AA contrast: 4.5:1 for normal text and 3:1 for large text.
- Support keyboard, pointer, and touch paths for primary actions. Provide visible labels for important actions.
- Respect reduced motion, text scaling, high contrast, DPI changes, and localization. Motion acknowledges an action; it must not become ambient decoration.
- Every destructive operation needs explicit scope, confirmation when appropriate, and an undo or recovery story consistent with the product's data model.
- Empty, loading, stale, unavailable, partial, failed, and successful states must be distinct. Never imply a backend action from a local-only toggle.
- Do not invent telemetry, previews, test success, hardware capability, synchronization, or completion state. Show provenance and timestamps where applicable.

## 4. Product adapters

| Repository | Interface direction | Preserve |
|---|---|---|
| DAK | Mora desktop/shell: persistent context bar, application workspace, quick controls, app-specific content panels, and contextual preview only for a real open task | DAK's 65/25/10 black-white-yellow identity, Mora surface language, and all UI/BACKEND/POLICY/GATE boundaries |
| Reaper | Native language workbench: compact command bar, activity rail, editor-first workspace, collapsible inspector, diagnostics/output strip, and project context | Source editor priority, canonical language-service behaviour, capability-gated commands, real compiler/debugger status, and existing shortcuts |
| Pytyliki | Processor workstation: device/CPU overview, measurement and test views, read-only data tables, compact filter strip, and report/export actions | Native C11 Win32 surface, read-only measurement semantics, white/blue/red functional meaning, DPI/accessibility rules, and no fabricated telemetry |
| OPlague | Device/driver workbench: inventory-first workspace, explicit read-only status, bus/category filters, item details, evidence and export actions | Read-only boundary, actual detected inventory, disabled privileged actions, and truthful unsupported/unavailable states |
| VentuSample | Audio-workshop layout: generation controls, real sample preview where available, parameter groups, preset actions, output/history panel, and export status | Existing audio-generation model, sample/preset semantics, local-first export boundary, and separation of audio-only modules into this repository |
| Kaskad | Editorial research reader: calm sticky navigation, reading column, section index/filter chips, formula/evidence panels, and source links | Static semantic HTML/CSS architecture; research documents remain authoritative; no UI rewrite of definitions, proofs, numbers, or epistemic status |
| Ynifed | No graphical shell is currently established. Keep CLI/docs readable and machine output structured; apply this contract only if a real GUI is later approved | Do not invent a desktop shell or add a new runtime solely for visual consistency |
| MEMENTO | RIFT attention workspace when hosted: responsive sticker board, tag/status/priority filters, detail sheet, history and undo-first actions | Existing typed/versioned sticker contracts, deterministic projections, bounded history, stale-safe undo/redo, and explicit local/outbox boundaries |

## 5. Implementation boundaries

The UI is a presentation and interaction layer. It must dispatch through each repository's existing public contracts and capability checks; it must not duplicate domain state or bypass the native service boundary.

A screenshot or mockup is not proof of implementation. Mark preview-only, planned, partial, delegated, and unavailable capabilities accurately. Capture screenshots from the running application before claiming a visual feature is shipped. Do not add a frontend framework, remote font dependency, telemetry service, or background polling loop merely to achieve visual parity.

## 6. Acceptance checklist

- [ ] The primary product task remains visually dominant.
- [ ] Top bar, action row, filters, and context cards appear only where they improve the workflow.
- [ ] Wide, medium, narrow, 200% zoom, and high-DPI layouts reflow without losing state or clipping actions.
- [ ] Keyboard focus, touch targets, labels, contrast, and reduced-motion behaviour pass review.
- [ ] Opaque data surfaces remain legible; optional materials have opaque fallbacks.
- [ ] Every status and metric has a real source or is explicitly marked unavailable/unmeasured.
- [ ] No product branding, domain semantics, APIs, data contracts, or authority boundaries are silently changed.
- [ ] Visual regression evidence comes from the running product, not a concept image.
