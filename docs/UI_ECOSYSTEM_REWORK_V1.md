# IVHS UI Ecosystem Rework v1

**Status:** implementation contract and rollout map  
**Branch:** `ui/stack-foundation-2026-12`  
**Scope:** native application interfaces, desktop shells, workbenches, game UI and editorial surfaces across the connected portfolio.

## 1. Design objective

Build one recognizable product family without flattening every application into the same shell. Share visual grammar, semantic tokens, accessibility behavior, interaction states and versioned exchange contracts. Keep each product's own domain layout, information density, signature graphics and renderer.

The common construction language is **Neo-Industrial / Future Luminous Functionalism**: deliberate geometry, calm chassis, legible data planes, restrained material depth and precise controls. The Noir / Chalk / Signal palette is a family reference, not permission to repaint product data, semantic status, waveforms, proofs or technical measurements.

## 2. Layered architecture

1. **Product policy — Reaper.** Reaper-language UI profiles describe screens, commands, capabilities, keyboard actions and state transitions. UI policy does not own compiler, kernel, DSP, proof or merge semantics.
2. **Visual contract — Reaper design-system.** Versioned JSON tokens define color roles, typography roles, spacing, radii, elevation, focus and motion. Each product retains its local palette adapter.
3. **Native renderer — product repository.** The target-native host renders controls, text, window behavior, accessibility tree, input and DPI. No mandatory Electron or WebView dependency is introduced.
4. **Domain services — owning repository.** UI calls the product API and displays returned data. It never fabricates progress, hardware state, compiler results, audio output, render completion or merge state.
5. **Cross-repository exchange — versioned contracts.** Integrations pass bounded, validated manifests, snapshots, receipts or assets. Do not import another product's private source or link its private runtime into the UI.

## 3. Native stack map

| Repository / product | Primary UI stack | Surface and visual direction | Integration role |
|---|---|---|---|
| **Pytyliki** | Python Tk/ttk shell + C11/CMake measurement core | Processor Engineering Workbench; dense measurement tables, topology and evidence views | Reuse Reaper UI policy; expose bounded host evidence to Duck, Reaper and OPlague through typed contracts |
| **Reaper** | Native Win32 C shell + RichEdit; Reaper-language Studio policy | Reaper Studio: project tree, source editor, compiler, diagnostics, typed IR and debugger | Own UI policy vocabulary and portfolio schema; keep compiler services renderer-independent |
| **OPlague** | Rust 2024 + compiled Slint UI | Device Workbench: inventory, package evidence, match review and explicit action preview | Consume Pytyliki hardware facts; publish read-only device evidence to Duck through contracts |
| **VentuSample** | C++20 / Qt 6 Widgets; QPainter custom surfaces; Qt Quick only for isolated high-motion panels where justified | Workstation: crate browser, chop view, drum/arrangement timeline, mixer and analysis | Own DSP and audio domain; provide reviewed audio assets/references to DIND and Potreby |
| **Duck / Mora** | Native Qt 6 Widgets shell + Qt Quick/QML for selected composited shell surfaces | OS desktop, capability center, windows, dock, launcher and system settings; BLACKLINE remains a distinct touch-first layout | Consume Pytyliki and OPlague evidence; launch registered workbenches without merging their private source |
| **Kaskad** | Swift package core exists; SwiftUI is a proposed macOS workbench adapter, not yet implemented | Research Workbench: source/claim index, proof obligations, finite lab and publication preview | Consume Reaper schemas and Pytyliki exact-computation receipts; mathematics remains canonical source |
| **SAM** | Python CLI as primary surface; Textual TUI is an optional proposal; current browser Control Room remains read-only fixture viewer | Gatehouse: eligibility reasons, queue plan, receipt and host-state reconciliation | Consume Reaper merge policy; GitHub remains the only merge authority and actuator |
| **Kungen** | MkDocs Material editorial site | Karate handbook and curriculum; quiet editorial layout, source notes, technique atlas and safe mobile reading | Documentation-only integration; no unrelated application surface |
| **Potreby** | C++20 game client; SDL3 proposed for native window/input/gamepad; custom game renderer; Dear ImGui only for developer diagnostics | Fighting-game presentation: roster, arena, 60 Hz combat HUD, move/impact cues and controller navigation | Consume approved audio/assets from VentuSample and launcher contracts from Duck; never change deterministic simulation timing |
| **DIND** | Reaper-language UI contracts + native host adapter; Qt 6 is a candidate renderer only after host/source qualification | Video/animation studio: viewer-dominant layout, media bin, frame-accurate timeline, inspector and render queue | Coordinate peer integrations by manifests; VentuSample owns audio; Reaper owns language semantics |
| **Builder-UPT** | Python Tk/ttk native desktop workbench | Project Foundry: project selection, toolchain inventory, plan preview, build log and release receipt | Package other repositories through manifests and safe adapters; no private source coupling |
| **Noi** | No UI source has been found in the current repository tree | UI work is intentionally unimplemented until the product source and runtime surface exist | Do not invent app screens or upload a generic HTML shell |

This is deliberately a **broad stack, not a framework mandate**. Qt 6 is reused where a Qt application already exists or where a native renderer is justified. Slint is kept for OPlague's compiled native surface. Win32 remains the Reaper host. Tk/ttk remains adequate for focused Python workbenches. SDL3 is scoped to a game client; Dear ImGui is scoped to development diagnostics, not primary consumer navigation. SwiftUI and Textual are proposals, not existing implementations.

## 4. Shared component grammar

All applicable renderers map these roles to native controls:

- **Shell:** title/context, primary navigation, command/search entry, status and window actions.
- **Workspace:** one dominant task surface, with secondary tools collapsible but not hidden when safety-critical.
- **Inspector:** metadata and editable parameters separated from the primary task.
- **Collection:** search, filter, sort, selection, bulk-action preview and clear empty state.
- **Timeline/canvas:** domain renderer with stable coordinates, zoom, selection, snapping, keyboard commands and high-DPI handling.
- **Feedback:** progress, validation, warnings, destructive confirmation, cancellation, success receipt and recoverable errors.
- **Accessibility:** keyboard traversal, visible focus, screen-reader names, scalable text, high-contrast mode and reduced-motion path.

A screen must have truthful loading, empty, error, disabled, pending and success states where those states can occur. Unknown is not zero. Planned is not running. A request accepted by a host is not a completed host action.

## 5. Visual and motion rules

- Three visible elevation levels maximum: base, work surface and overlay/control.
- One primary action per task area; secondary actions remain contextual.
- Inter / system sans for UI text; JetBrains Mono or IBM Plex Mono for code, IDs, measurements and receipts when installed.
- Minimum 44 logical px targets for touch-facing controls; desktop pointer-only controls may use native platform sizing.
- WCAG AA contrast as the baseline; focus indicators are not removed.
- Respect operating-system DPI, text scaling and reduced-motion preferences.
- Motion is short state feedback, never continuous decoration. No blur-heavy backdrops behind data.
- Keep domain colors meaningful: waveform, syntax, severity, game state, proof state and hardware status are not brand accents.
- Responsive layouts reflow panels; do not shrink text or crop primary actions to preserve a fixed desktop grid.

## 6. Cross-repository boundaries

- **Reaper** owns language syntax/semantics and the common UI-policy schema.
- **Pytyliki** owns hardware characterization and bounded native measurement.
- **OPlague** owns device and driver evidence; host mutation remains separately gated.
- **VentuSample** owns audio, DSP, generation and offline rendering.
- **Duck** owns OS, shell, device ABI and capability policy.
- **Kaskad** owns mathematical records, proof status and research provenance.
- **SAM** owns merge eligibility, queue planning and auto-merge request; never bypass GitHub protections.
- **Kungen** owns karate handbook/curriculum and editorial source provenance.
- **Potreby** owns fighting-game rules, asset mapping and deterministic simulation.
- **DIND** owns video/animation editorial, compositing and render workflow.
- **Builder-UPT** owns build planning, toolchain detection, execution receipts and packaging.
- **Noi** remains untouched beyond this profile until a real UI source is present.

Exchange contracts and receipts instead of copying code. A product may consume another repository's public manifest, schema or asset bundle; it must not take ownership of its implementation.

## 7. Rollout and acceptance gates

**Wave A — profiles and tokens.** Add a per-repository implementation profile, connect it to the Reaper schema, map local palette adapters and record source maturity. Done only when every profile validates against the schema.

**Wave B — shared native grammar.** Implement shell, workspace, inspector, collection, command palette, status/receipt and focus primitives in each existing renderer. Keep platform controls native.

**Wave C — domain screens.** Rework one high-value workflow per app first: Pytyliki benchmark run; Reaper compile/debug; OPlague inventory/match review; Ventu chop/arrangement; Duck launcher/settings; Kaskad claim/proof review; SAM gate/receipt; Kungen technique reading; Potreby roster/combat HUD; DIND viewer/timeline; Builder-UPT plan/build; Noi only after source discovery.

**Wave D — verification.** Build each app using its pinned toolchain; run UI/component tests; capture screenshots at supported sizes; verify 100%, 150% and 200% display scaling where supported; test keyboard-only and reduced motion; review empty/error/pending states; compare render and interaction against baseline.

A UI profile is architecture evidence only. It is not a claim that the corresponding screen has been redesigned, built, packaged or verified.
