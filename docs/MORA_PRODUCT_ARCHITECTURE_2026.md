# MORA 2026 · Иван-VHS Product Architecture

**Visual contract:** MORA v3 · **Design manifesto:** Future Dirty Swag & Uptown Bounce 2026  
**Theme modes:** MORA Light / MORA Dark · **Iconography:** MORA SVG sprite v1  
**Scope:** Reaper, Pytyliki, DAK, OPlague, VentuSample, Kaskad

## 1. Product architecture

MORA is a shared presentation and interaction contract, not a shared application runtime. Each repository retains its native language, domain model, storage, service boundary, platform adapter and release workflow. The shared layer standardizes visual tokens, interaction geometry, accessible states, navigation grammar, icon silhouettes and visual verification.

The ecosystem follows a **six-product / one-visual-contract** architecture:

| Product | Primary user job | Native presentation | Domain authority |
|---|---|---|---|
| Reaper Studio | Author, inspect, run and debug code; manage projects and runtimes | Tk desktop IDE + Kontexa local web workspace | Reaper parser, type/runtime, debugger, project services |
| Pytyliki Processor Lab | Inspect processor capabilities, run bounded benchmarks, inspect memory/DSP evidence | Win32 C workstation | C11 processor/benchmark/audio core |
| DAK / DuckOS | Navigate the OS, launch applications, switch workspaces and inspect system state | Desktop/mobile-responsive web shell + native OS shell | DAK window/workspace policy, local host and capability broker |
| OPlague Device Workbench | Scan and inspect devices, inspect evidence, verify local data-only bundles | Rust + Slint native workbench; auxiliary Tk tools | Rust application services and `oplague-core` |
| VentuSample Audio Workshop | Create sessions, edit patterns/samples, process audio and queue offline renders | Qt Widgets desktop application | C++ session/generation/DSP/render services |
| Kaskad Research Atlas | Read, compare and cite mathematical research artifacts | Static responsive website | Canonical Markdown, LaTeX, formal artifacts and proof records |

The visual contract is shared. Domain behavior is not. A processor benchmark cannot become an OS service action; a device scan cannot become a driver mutation; a render queue cannot enter the audio callback; a computational result cannot become a formal proof by presentation choice.

## 2. Common application composition

A MORA application is composed from the following semantic regions. A product can omit a region when its workflow does not need it; no product should show fake telemetry or inert affordances.

1. **BrandStrip** — product identity, project/workspace name, local/remote trust boundary and runtime state.
2. **NavigationRail / PocketNavigation** — persistent primary destinations, selected state and predictable back/home semantics. The rail collapses to compact navigation on narrow layouts.
3. **CommandSurface** — keyboard-first search and actions from a product-owned command registry. Search does not grant authority.
4. **WorkspaceCanvas** — the primary editor, device graph, audio workspace, OS desktop or research article.
5. **InspectorPanel** — contextual metadata, properties, dependencies, warnings and permitted operations.
6. **EvidenceRow / ActivityFeed** — status word, icon, source reference, timestamp and freshness. It must not infer success from color alone.
7. **StatusBar** — session, workspace, runtime, job and trust-boundary information.
8. **SystemOverlay** — settings, confirmation, permission, help and non-destructive dialogs.

## 3. Product screen maps

### Reaper Studio

- **Studio Hub / Project**: recent project, active file, runtime, diagnostics and project actions.
- **Code Studio**: project tree, editor, outline/inspector, diagnostics, output and debugger.
- **Runtime & Debug**: execution state, breakpoints, call/variable inspection and explicit stop/continue/step actions.
- **NOO TAH / Node.js**: JavaScript and Node runtime integration, distinct from the Reaper runtime.
- **Embedded C**: project creation, MCU profile inspection, build and evidence.
- **Command Palette**: search over registered IDE actions, keyboard navigation and escape-to-return.
- **Preferences**: MORA theme, editor scale, motion and accessibility.

Kontexa is a separate local web workspace: Translate, Glossary, History, Document Map, Insights and Report. Its own local state is isolated from Reaper source/runtime state.

### Pytyliki Processor Lab

- **Processor Overview**: actual CPU identity, ISA and topology; source and freshness.
- **Processor Suite**: bounded integer, memory and matrix benchmarks with parameters, checksum and integrity result.
- **Metric Lab**: metric provenance and units; no synthetic performance readings.
- **Embedded C**: MCU profile, memory map and validation evidence.
- **Audio Lab**: local-buffer DSP controls and quality/export status.
- **Source Review**: read-only diagnostics and evidence for inspected code.
- **Motion / Theme Settings**: MORA mode, reduced motion and eco visuals.

### DAK / DuckOS

- **Desktop / Home**: dock, launcher, recent workspaces and system status.
- **Application Catalog**: registered apps, trust metadata and launch actions.
- **Workspace Switcher**: home, studio, play and system workspace profiles.
- **Window / App Surface**: window title, content, close/minimize and focus lifecycle.
- **Command Palette**: fixed command registry with keyboard and touch access.
- **Notifications / Quick Settings**: explicit status and available user settings.
- **System / Federation Inspector**: host, runtime and app capability metadata.

The responsive shell adapts the navigation rail, dock and panel placement. The native compositor and window manager remain independent from browser layout and cannot be driven by theme code.

### OPlague Device Workbench

- **Overview & Pulse**: real inventory, scan state and warning summary.
- **Bus Topology**: PCI/PCIe/USB graph and selected-device inspector.
- **UDRV Unifier / Package Forge**: input selection, manifest, data-only build and verification.
- **Driver Evidence**: verified / invalid / unknown states with provenance.
- **Latency Lab**: provider measurements; unsupported values display N/A.
- **Settings**: MORA Light/Dark, accessibility and reduced motion.

Device inventory and evidence inspection remain read-only. A themed button is not a capability token.

### VentuSample Audio Workshop

- **Workshop / Session Hub**: project, BPM, key, sampler profile and session context.
- **Pattern & Sample Bench**: sampler configuration, pattern and deterministic generation controls.
- **DSP / Quantum Audio Lab**: waveform, spectrum and local-buffer processing.
- **Preset Browser**: compatible presets, packs and metadata.
- **Render Queue**: offline jobs, sample rate, channels, frame count, seed and local destination.
- **Diagnostics / Mastering**: validation, mastering chain and export evidence.
- **Preferences**: MORA, motion, audio device and accessibility.

UI and render orchestration stay outside real-time audio callbacks. Theme animation never touches DSP buffers.

### Kaskad Research Atlas

- **Research Atlas**: research families, corpus entry points and active revision.
- **Theory / Definitions**: canonical statements and notation.
- **Claims & Proofs**: theorem status, proof artifacts and review state.
- **Counterexamples**: explicit models and limitations.
- **Computational Evidence**: reproducible experiments with a label distinct from proof.
- **References / Changelog**: citation links and immutable source history.

The site remains static and read-only. CSS cannot modify axioms, definitions, theorem statements, mathematical notation or epistemic status.

## 4. State model and data flow

Each product separates four state classes:

| State class | Examples | Persistence |
|---|---|---|
| Presentation | Theme, reduced motion, scale, density, panel split | User preferences; versioned and migratable |
| Navigation | Current destination, back stack, selected workspace/item | In-memory; URL/hash where suitable |
| Domain | Project, device inventory, session, evidence, research records | Owned by the product's domain layer |
| Activity | Scan, build, benchmark, render, export and validation progress | Job/event service; source and timestamps retained |

The common interaction flow is:

`User intent → view/controller → validated product action → domain service or local adapter → typed result/event → state projection → UI`

Rules:

- Views emit typed intents. They do not call arbitrary shell commands, privileged APIs, hardware registers or remote endpoints.
- Domain services own authorization, validation, quotas, job lifecycle and data persistence.
- Long-running work reports progress through a queue/event adapter; rendering remains on the UI thread.
- Every metric has units and provenance. An unavailable value remains unavailable.
- A theme or navigation transition is presentation state; it never mutates domain state.
- A confirmation dialog is not a substitute for backend authorization.

## 5. Navigation and responsive behavior

- **Wide desktop (≥1200 px):** persistent rail, primary workspace, inspector and status bar.
- **Compact desktop (800–1199 px):** narrower rail and collapsible inspector; primary workspace retains priority.
- **Tablet / large phone (480–799 px):** compact navigation, stacked panels and contextual inspector sheet.
- **Phone (320–479 px):** single-column destination, bottom/compact navigation, full-width critical actions and predictable back stack.

The responsive web surfaces (DAK, Kontexa, Kaskad) preserve their own page/route behavior. The native Windows, Slint and Qt applications remain desktop-targeted in this release train. This implementation does **not** claim new native Android or iOS application targets; those require separate platform projects, lifecycle/accessibility testing and native build pipelines.

## 6. MORA visual and interaction contract

The source of truth is each repository's `mora/theme.json`; the central schema and validator gate its compatibility.

- **MORA Dark:** smoked charcoal, warm stone text, brushed-gold action and restrained cool signals.
- **MORA Light:** warm porcelain, deep walnut text, bronze action and muted teal focus.
- Product identity accents remain distinct: gold/violet (Reaper and DAK), gold/cyan (Pytyliki), blue/coral (OPlague), violet/mint (VentuSample), jade/gold (Kaskad).
- Surface opacity remains high. Glass is reserved for framing/overlays; editors, tables, equations, logs and diagnostic content use opaque surfaces.
- 8 px layout grid with a 4 px base unit; 44 px minimum interactive targets; visible 2 px focus.
- Button states: idle, hover, focused, pressed, disabled. Pressed states sink; idle states use a subtle top highlight/lower edge.
- MORA icon sprite uses 24×24 symbols, 1.8 px strokes, round joins and `currentColor`. Status requires both icon and text.
- Standard motion: 90 ms feedback, 150 ms component transition, 210 ms spatial transition. Uptown spring is reserved for non-critical navigation and selection. Reduced-motion sets non-essential duration to zero; eco-visuals cap it at 80 ms.

## 7. Native adapters

MORA does not force a single UI framework across the ecosystem:

- Tk: semantic palettes, ttk styles, editor/menu and native widget adapters.
- Win32: RGB tokens, owner-drawn button bevel/pressed states, DPI-aware layout and keyboard focus.
- Slint: native vector components and typed callbacks.
- Qt Widgets: palette-to-QSS mapping, accessible target sizes and native focus/pressed states.
- Web: CSS custom properties, responsive layout, reduced-motion and inline SVG sprite usage.
- Static HTML: semantic document structure, responsive CSS, source-linked content and no fabricated app state.

## 8. Security, correctness and quality gates

1. Theme JSON validates against MORA v3 schema and WCAG AA text pairs.
2. Icon sprite validates XML structure, unique IDs, viewBox and required symbols.
3. Component descriptor pins theme path, design system version and iconography version.
4. Product-specific workflow tests remain required; the central matrix rechecks each immutable component SHA with the shared Reaper policy runtime.
5. Existing backend/security/domain gates remain authoritative.
6. A screenshot/visual regression baseline should be added per platform before stable release; no screenshot pass is claimed by this source-only change.
7. Reduced-motion, keyboard focus, touch targets, DPI scaling and high contrast remain release criteria.

## 9. Delivery roadmap

- **Stage A — Foundation (this PR train):** MORA v3 semantic tokens, palettes, icon sprite, native adapters, documented screen maps and cross-repository manifest validation.
- **Stage B — Screen completion:** implement any missing product panels against the documented screen map; bind every displayed metric/action to a real domain source/typed intent.
- **Stage C — Visual QA:** platform screenshots at phone/tablet/desktop breakpoints, high-DPI and reduced-motion captures; compare with approved baselines.
- **Stage D — Accessibility and performance:** keyboard-only pass, screen-reader labels, contrast verification, layout/paint budgets, low-power and long-session testing.
- **Stage E — Stable promotion:** reconcile PR branches with main, refresh immutable component pins, pass the six-repository and global DAK release gates, obtain human approval and only then tag a stable version.

## 10. Explicit non-goals of this UI train

- No blind rewrite of functioning product/domain logic.
- No production placeholders, fabricated telemetry or dummy proof status.
- No new remote SaaS service, database, broker or network listener solely for styling.
- No privilege escalation through controls or visual states.
- No claim that all six desktop projects have native Android/iOS targets.
- No claim of stable/production readiness until CI, review, merge and global release evidence are complete.
