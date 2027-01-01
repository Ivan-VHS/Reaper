# Ivan-VHS — Complete Application Visual Surface Standard v1

**Status:** portfolio-wide UI inventory and acceptance standard.  
**Scope:** every desktop, browser, mobile, workbench and documentation-led product surface in the Ivan-VHS portfolio.  
**Purpose:** make each working screen, window, panel, catalogue, editor, settings area and dialog feel deliberately designed without making different products look like copies of one another.

This standard is an implementation map, not a claim that every listed route is already implemented. A catalogue declaration, mock-up, design document or browser preview is not proof of a native application or host capability.

## 1. Shared visual language

### 1.1 Structural palette

The interactive chrome shares a restrained black / white / yellow language:

| Token | Value | Use |
|---|---|---|
| Obsidian | `#050505` | Desktop canvas, editor chrome, deep surfaces |
| Carbon | `#101010` | Main panels and window bodies |
| Graphite | `#181818` | Raised cards, toolbars and secondary surfaces |
| Chalk | `#FFFFFF` | Main text, key figures and icons |
| Soft white | `#E5E5E5` | Secondary content |
| Ash | `#A6A6A6` | Supporting labels and metadata |
| Solar | `#FFE600` | Primary actions, selected items, focus and active state |
| Hairline | `#353535` | Dividers and surface edges |

Yellow is not a background wash. Reserve it for meaningful interaction and navigation states. Keep text readable, label status in words, and do not use hue as the only carrier of meaning.

A product may retain its authored logo, illustration and editorial identity. The common interface chrome remains neutral; product personality is expressed through layout, typography, domain graphics, density and interaction rhythm rather than competing accent palettes. KUNGEN's Quiet Prism artwork and VentuSample's waveform/spectral content remain authored content, not generic shell controls.

### 1.2 Shared component grammar

Every relevant product uses a consistent family of parts:

- **Application frame:** title/context, navigation, primary work area, status and window actions.
- **Navigation:** compact sidebar or domain tabs, active selection, visible context and predictable back/close behavior.
- **Working surface:** editor, table, timeline, canvas, device tree or document pane with clear hierarchy.
- **Inspector:** selected-object metadata, provenance, parameters, diagnostics or contextual actions.
- **Command surface:** search, command palette, filters and recent items.
- **Dialogs:** consistent title, description, safe action ordering, explicit cancel/close and keyboard focus.
- **Settings:** grouped preference rows with current values, reset behavior and persistence status.
- **Feedback:** toast, progress, state label, empty state, error and recovery action.

Shared tokens: 4 / 8 / 12 / 16 / 24 / 32 px spacing; 22 px window radius; 14–16 px card radius; 9–11 px control radius; 44 px interaction targets where practical. Use clear typography and a readable technical mono face for IDs, paths, commands and measurements.

### 1.3 Motion and access

Use short, purposeful feedback transitions (roughly 100–180 ms), no perpetual ambient motion, and no movement that competes with the task. Reduced-motion preferences suppress nonessential transitions. Preserve keyboard operation, visible focus, accessible names, sensible zoom and responsive layouts.

## 2. Screen-state coverage

Each application must design its actual states, not just its default screenshot:

1. First launch / welcome / recovery.
2. Ready, populated and active-work states.
3. Empty workspace, empty catalogue and no search results.
4. Loading, queued, processing and completed states.
5. Selected, focused, hovered, pressed and disabled controls.
6. Validation error, failure, retry and cancellation.
7. Missing device, missing dependency, unsupported target and unavailable host adapter.
8. Permission denied, approval required and destructive-action confirmation.
9. Unsaved changes, save success and save failure.
10. Preview / read-only / host-connected states, clearly distinguished.

Progress is shown only when backed by real progress data. Demo values are visibly labelled as demo. A disabled action explains why it is unavailable and what prerequisite is missing.

## 3. Product-by-product surface inventory

### 3.1 Duck / Mora — operating-system desktop and application suite

**Shell surfaces:** desktop/home, workspace switcher, launcher/catalogue, search and command palette, task dock, notifications, quick settings, wallpapers/appearance, accessibility, windows overview, snap preview, file manager, window strip, context menus, app detail dialogs and system control panels.

**System windows:** DAK Store, Reaper Terminal, Workspaces, Control Center, Expedition/file workspace, Mora Monitor, Kavun, VHS Visual Studio, Cloud and SetupUP. Each window needs its own overview, domain content, empty/denied/error states, settings where supported, and close/minimize/restore behavior.

**Registered app catalogue:** Kavun, Ka-bon, Gloverty, Po, Illidia, Unify, Sestem, SetupUP, Orriganize, Abriganza, Seu-Beu, Love-IL, Poi, Poi-2, Po-2, GameCharager, EXEdotEXE, Red Sparrow, Mora AI, Security, Updates, Runtime, Workspace, Provenance, Continuity, Mora Boost, Desktop, Mora Commons, Jora and Beelzebub AV.

These entries are routed according to their declared surface type. A route card is not evidence of a shipped native executable. Implement the relevant surface family for each app when its actual app implementation exists: gallery/library, accounts/transactions, automation flow, place/route, game-library/launch profile, device/process inspection, productivity/calendar, notes/knowledge, compatibility, creative canvas, AI workspace, trust/provenance, update/runtime and security casework.

**Potreby:** a completely offline 1-v-1 fighting game. Its visual inventory is title, fighter selection, arena/round presentation, fight HUD, pause, training, results and local settings. Do not add matchmaking, online multiplayer, network status, servers or online-dependent panels.

**Audio ownership:** audio creation, sample generation, beat arrangement, mixing, audio effects and audio-production workspaces belong to VentuSample. Duck may expose ordinary system device/volume preferences; it must not grow a second creative audio application or audio-production module.

The native shell, browser shell and mobile PWA are separate implementation surfaces. Their visual language can match; their capabilities and available settings must be labelled according to the actual host adapter.

### 3.2 Reaper — programming language and Reaper Studio

**Primary workspaces:** project/recent files, project explorer, source editor with tabs and line/column status, run/build/compile toolbar, target/configuration chooser, diagnostics list, jump-to-source, debugger, variables/inspection, IR/conformance inspectors, command palette, plugin and settings panels.

**Required window states:** dirty/clean editor, queued/running/succeeded/failed/cancelled task, syntax and semantic diagnostics, empty explorer, missing runtime/toolchain, debugger paused/running, worker cancellation, stale-result protection, zoom and DPI scaling.

Keep editor/source surfaces deliberately dark when that improves syntax reading. Preserve token semantics; the yellow brand color is for caret, selection, active tab and focus, not a blanket replacement for syntax colors.

**Boundary:** Python reference runtime remains the behavioral reference; the native C17 compiler is a limited subset. Do not make the UI imply backend parity or successful execution before the worker accepts the task.

### 3.3 Pytyliki — processor and measurement Workbench

The current Workbench has one main window with seven in-window work areas:

- Overview
- Processor
- Measurements
- Reports
- Console
- Capabilities
- Settings

It also uses native Open/Save dialogs, repeat configuration and About. Keep one persistent shell rather than spawning separate windows for each page. Use an instrument-grade hierarchy: measured values, units, run configuration, integrity, checksums and evidence are primary; decoration is secondary.

Only report real processor facts and measured results. Do not fabricate completion percentages or expose firmware, voltage, clock, driver or scheduler controls through a read-only diagnostic adapter.

### 3.4 OPlague — device and driver evidence Workbench

Cover the actual frontend entry points separately: Python/Tk Workbench, Rust/Slint desktop workspace and HTML preview. Preserve their differences until parity is implemented and verified.

Surface families: device inventory and identity, topology, driver/package inspection, INF/ZIP/UDRV metadata, hardware-ID candidates, signature evidence, local evidence cases, reports/export, inspection plans, typed change plans, approval/confirmation, recovery review and settings.

Inventory and package inspection are non-mutating. System-changing device/driver actions belong to the separately qualified Windows lifecycle path and must show exact target, review, approval, elevation, verification and recovery status. Never make a candidate match look like a safety verdict.

### 3.5 VentuSample — the single audio-production workstation

VentuSample owns every creative audio-production surface in this portfolio.

**CRATE rooms:** Crate, Chop, Pocket, Drum, Loop, Arrangement, Texture, Beat Routing, Mix and Print.  
**DAW workspaces:** tracks, arrangement/timeline, takes, buses, mixer, routing, inserts/effects, device setup, master, offline bounce and export.  
**Generator and library surfaces:** seed/style/parameter setup, deterministic generation, composition rework, source slicing/resampling, Music DNA analysis, presets, creative sessions, packs and manifests.  
**Dialogs and settings:** project/session state, audio input/output selection, plug-in availability, export contracts, analysis details and preset persistence.

The interface must preserve the signal meaning of waveforms, spectra, peak/RMS/LUFS, timing and metering. Shared shell colors must not recolor measured audio data.

**Important implementation boundary:** current DAW v1 is limited. Project save/load and crash recovery, undo/redo, waveform editing, clip trim/fades, grid/snap, loop/punch, MIDI instruments/piano roll, send/automation editors, VST3 editor embedding, plug-in state persistence, automatic delay compensation, sidechain/multi-bus layouts and high-quality sample-rate conversion are not yet provided by the current desktop UI. Design these as clearly staged future surfaces, not as working controls.

### 3.6 Kaskad — mathematical research and K3 workbench

The native research workbench has a three-zone layout:

1. Source Library.
2. Central editable Workbench.
3. Provenance / boundary Inspector.

Its menus and actions cover curated source navigation, explicit local file open, bounded offline search, editable working copy and separate draft saving. Add clear unsaved-draft, source-protected, search-disabled-while-dirty, narrow-window inspector-collapse and validation states.

The research workbench is not Kaskad Studio or a proof assistant. Do not present a native source editor as an automatic proof or as authority to overwrite canonical research records.

### 3.7 SAM — Merge Control Room

The existing browser workbench is local and read-only. It evaluates built-in or imported JSON eligibility fixtures. Its core view should prioritize repository/PR identity, draft/open state, check presence and result, approvals, resolved threads, labels, auto-merge intent, policy decision and missing evidence.

Provide clearly separated input/import, result summary, record detail, eligibility reasons and fixture/error states. Do not show a “merge now” control or imply GitHub requests, auto-merge requests or remote mutation from the local fixture UI. The actual GitHub adapter remains a separate execution boundary.

### 3.8 KUNGEN — learning system and published handbook

Treat KUNGEN as a reading and learning product rather than a generic admin dashboard. Cover home and curriculum, learning route, Kihon technique library, Kata and Bunkai, Renkei catalogue, Kumite/practice safety, terminology, research references, lesson material and editorial/visual atlases.

Use stable reading navigation, clear hierarchy, search, section progress where real, source/term links, print-friendly layouts and mobile reading states. Preserve the authored Quiet Prism and KUNGEN brand artwork in editorial content; keep interactive controls consistent with the portfolio shell grammar.

### 3.9 MEMENTO and Ynifed

Their product scopes are present in the portfolio index, but their repository trees were not available for inspection in this pass. Their detailed screen inventories and code changes remain pending source verification. Do not claim their UI has been audited or updated until their actual application sources are accessible.

## 4. Domain-specific layout personalities

| Product | Visual composition | Primary information |
|---|---|---|
| Duck / Mora | Spacious desktop shell, calm spatial layout | Workspace, applications, windows and system state |
| Reaper | Editor-first, keyboard-oriented IDE | Source, diagnostics, run/debug and compiler target |
| Pytyliki | Instrument-grade measurement bench | Hardware facts, runs, units, integrity and reports |
| OPlague | Forensic evidence console | Device identity, package provenance, unknowns and plan review |
| VentuSample | Tactile production studio | Timeline, sample, tracks, signal, routing and print |
| Kaskad | Three-zone research desk | Source, editable draft and provenance boundary |
| SAM | Decision/control room | Eligibility facts, policy result and missing gates |
| KUNGEN | Quiet editorial learning space | Curriculum, technique, practice and reference |

The same spacing, focus, controls and dialog logic should be recognizable across products, while the central work surface remains specialized.

## 5. Acceptance matrix

A product is visually complete only when every implemented route has evidence for:

- Main state and at least one realistic populated state.
- Empty and no-results state.
- Busy / pending state where the work is asynchronous.
- Validation/error state and recovery route.
- Focus, keyboard navigation and disabled controls.
- Relevant settings and persistence.
- Window/dialog open and close behavior.
- Narrow window and high-DPI scaling.
- Reduced-motion behavior.
- Accurate capability and permission labels.

For every new screen, record the route, owning repository, implementation file, data source, host dependencies, supported interactions, empty/error states and verification evidence. Screenshots alone are not acceptance evidence: interaction and contract tests must still pass.

## 6. Implementation order

1. Stabilize shared visual tokens and shared components.
2. Complete the operating-system shell: catalogue, windows, settings, file panels and accessibility.
3. Complete each independent Workbench using its real implemented capabilities.
4. Complete VentuSample's production and DAW workspace within the explicitly documented feature boundaries.
5. Apply the content-first layout to KUNGEN.
6. Reconcile MEMENTO and Ynifed only after source access and inspection.
7. Capture desktop/mobile screenshots and run each repository's own tests. Do not infer one repository's success from another repository's build.

This document is the common visual acceptance contract. It does not authorize repository renames, schema changes, ABI changes, permission broadening or changes to execution behavior.
