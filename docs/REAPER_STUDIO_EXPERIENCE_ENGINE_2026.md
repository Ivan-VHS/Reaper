# Clo Reaper Studio Experience Engine 2026

**Schema:** reaper.studio-experience.v1  
**Evolution schema:** reaper.studio-evolution.v1  
**Executable source:** frameworks/studio_experience.rpr, frameworks/studio_evolution.rpr and applications/studio_experience/backend.rpr  
**Runnable application:** applications/studio_experience  
**Maturity:** executable Reaper reference contracts plus a local Python project/document compatibility adapter; native presentation and desktop host integration remain pending

## Backend service boundary

Reaper-native Studio operation, capability, session, job-transition, stale-result and evidence policies are implemented in applications/studio_experience/backend.rpr. A local Python reference host adapter in reaper/studio_backend.py currently provides bounded project/document storage and delegates language checking to the existing BackendService. The desktop Studio exposes explicit managed-project creation/opening, managed saves and asynchronous service-backed checks over the live editor buffer; stale worker results are rejected.

This adapter is a transition host boundary, not the final native implementation. It has no remote listener, process launcher or hardware access; native DABI64 bindings, cross-process session coordination, compiler/build service, test discovery and unified debug sessions remain pending. See [Clo Reaper Studio Backend v1](REAPER_STUDIO_BACKEND_V1.md) for the exact API, safety limits and verification scope.

## Purpose

The Studio Experience Engine turns the 2026 design decisions into executable Reaper data and validators. It is not another visual mock-up and does not replace the native UI toolkit owned by each product.

Reaper owns the canonical experience vocabulary, product profile metadata, UI policy, evidence state, graph provenance and proposal lifecycle. Native toolkits own rendering and input. The host adapter owns all desktop effects and privileges.

## Shared experience contract

### Shell grammar

The shell has nine stable regions:

1. Global rail — explorer, search, graph, evidence, density and settings.
2. Workspace sidebar — product, project, session, files and domain navigation.
3. Command header — breadcrumb, scope, command palette and context actions.
4. Context toolbar — a small set of explicit actions for the active scope.
5. Primary section — source, session, inventory, metrics or workspace.
6. Inspector section — types, properties, signal, evidence or window state.
7. Graph mode — selectable, source-linked semantic or dependency graph.
8. Bottom drawer — output, diagnostics, progress and bounded evidence logs.
9. Status bar — textual task state, active context and real domain measurements.

The two working sections are independent surfaces. Wide layouts place them side by side; narrow layouts preserve the primary surface and move the inspector to a tab or sheet. Graph mode is interactive model data, not decoration.

### Keyboard and responsive behavior

- Ctrl+K opens the searchable command palette.
- Ctrl+B toggles the workspace sidebar.
- Ctrl+Shift+F searches the current workspace.
- Ctrl+Shift+G opens the graph.
- Ctrl+J toggles output and diagnostics.
- Esc closes a transient surface and returns focus to its invoking control.

Responsive breakpoints are wide above 1280 logical pixels, medium from 821 through 1280, and narrow at 820 or below. Narrow layouts must reflow or scroll; they must not silently clip an essential action.

The shared spacing scale is 4, 8, 12, 16, 24, 32 and 48 pixels. The preferred interactive target is 44 by 44 logical pixels where the host allows it. Focus is a visible 2-pixel ring. Normal text targets 4.5:1 contrast and large text 3:1.

### Mora Revival and semantic colors

Mora Revival is the shared Clo Reaper Studio presentation-token profile, not the DAK MORA desktop shell, window manager, compositor or session service: workspace #050505, primary surface #101010, elevated surface #171717, white primary text, muted metadata, quiet #343434 borders and gold #FFD700 actions. Clo Reaper Studio keeps its own #A78BFA product accent and #55C9B5 syntax/secondary accent. The Reaper product accent does not replace Mora action tokens.

Success #6EDAA3, warning #FFD700, error #FF7777 and information #79B8FF are separate semantic states. Every state also has a text or icon cue; color alone is insufficient. Syntax highlighting remains owned by the language service.

### Motion

The executable policy records 120 ms hover/focus feedback, 200 ms pane transitions and 320 ms contextual transitions. Reduce Motion and Eco Visuals cap any retained feedback at 80 ms and suppress nonessential movement.

Motion is presentation-only. It must never enter parsing, language services, build, debugger, benchmark, DSP or audio callback paths.

## Product experience profiles

| Product | Primary task surface | Inspector | Graph |
|---|---|---|---|
| Clo Reaper Studio | .rpr editor, project and language services | Types, diagnostics, symbols and debugger | Source → AST → typed IR → runtime |
| Pytyliki Station | Machine profile, CPU topology, XSTATE and bounded metrics | Capability and evidence inspector | CPU facts → XSTATE → measurement → evidence |
| OPlague Workbench | Read-only device, hardware ID and package inventory | INF, ZIP, PE/COFF and compatibility | Device → hardware identity → package → evidence |
| VentuSample Studio | Samples, deterministic recipe and timeline | Signal chain, routing and render evidence | Sources → generator → DSP → offline render |
| Kaskad | Mathematical source, notation and corpus | Typed KMIR, exact evaluation and proof obligations | Source → AST/KMIR → claim → evidence |
| DAK Desktop Shell | Workspaces, app groups, sessions and launcher | Active window, policy and recovery | Workspace → host windows → policy → snapshot |

The profile preserves product ownership. Pytyliki keeps its Win32/C11 boundary; OPlague remains a read-only inspection workbench; VentuSample remains Qt Widgets with audio work off the UI thread; Kaskad remains a mathematical profile inside Reaper; DAK remains a host-native shell, not a claim that the kernel compositor exists.

## Declarative component tree

The Studio shell is represented by an executable Reaper view-model module. Each node records its stable ID, parent, component role, shell region, accessible name, action identifier, initial state and focus order. The model validator rejects duplicate IDs, unknown regions, missing parents, invalid focus order and unknown product profiles. It generates eleven semantic nodes for each of the six product profiles.

This is the programmatic view contract the native renderer will consume. It is not a pixel renderer; input delivery, window creation, native painting and accessibility-tree export remain host responsibilities.

## Studio UI constructors

The [Studio UI Constructors v1](STUDIO_UI_V1.md) module adds twenty executable Reaper constructors for range, extent, stretch, duration, interval, scope, reach, breadth, width, distance, expanse, length, coverage, spread, scale, amplitude, sweep, expansion, traversal and extension surfaces. Each returns a validated semantic blueprint with declared constraints and a required host capability. The C17 `reaper_ui_extent` leaf library supplies shared geometry, snapping, interval/rectangle tests, responsive breakpoints, motion budgets and grid planning. Neither layer paints pixels nor dispatches host actions; those remain native adapter responsibilities.

## Evidence and graph truth

Graph edge records use the positional shape:

[from, to, relation, source_ref, evidence_ref, test_ref, state]

A verified edge requires both a source reference and an independent test reference. Planned, pending, sample, stale and unverified edges remain visibly distinct. A relationship without provenance cannot be promoted to verified.

The engine distinguishes sample, planned, pending, not_measured, not_evaluated, unverified, stale, failed and verified. Asynchronous work distinguishes queued, running, completed, failed and cancelled. UI state must be driven by the real host or worker result, not by a presentation-side guess.

## Evidence-governed self-development

The self-development loop is deliberately bounded:

observed → measured → diagnosed → planned → implemented → verified → reviewed → promotion_ready

Each transition requires evidence. Review and promotion preparation additionally require a named human reviewer. A proposal contains its issue, evidence reference, changed paths, acceptance tests, rollback reference and base revision. The validator rejects protected compiler/self-hosting/security paths and rejects external source transfer by default.

The engine can decide that a proposal is ready for the host's protected promotion workflow. It does not write source files, rewrite its own compiler, push commits, merge a pull request or publish a release. Repository writes remain explicit and human-reviewable. This is governed self-improvement, not uncontrolled self-modification or model training.

The learning record is accepted only with an evidence reference, a regression-test reference and a reviewer. This preserves a reviewable engineering memory rather than silently learning from unverified output.

## Reaper source API

The main API is exposed by three Reaper framework modules:

- studio_product_profiles(), studio_product_profile(id)
- studio_shell_nodes(product_id), studio_view_model_valid(product_id), studio_view_model_contract_valid()
- studio_layout_regions(), studio_theme_tokens(), studio_spacing_scale()
- studio_keyboard_contract(), studio_responsive_profiles(), studio_motion_contract()
- studio_contract_valid(), studio_graph_edge_valid(edge)
- studio_local_effects_check(effects, imports), studio_rollback_check(migration, rollback, fixtures)
- studio_proposal_create(...), studio_proposal_valid(proposal), studio_proposal_advance(...)
- studio_evolution_transition(...)
- studio_promotion_gate(...), studio_learning_record_valid(record)
- studio_adaptive_feature_catalog(), studio_adaptive_contract_valid()
- ephemeral surfaces, contextual tool projections, editable intent plans, semantic gravity and temporal layers
- agent takeover trails, privacy aura, cross-device handoff preflight, cognitive/accessibility profiles and eco render budgets
- WAL durability gates and universal rollback preview

Run the application and its deterministic checks from the repository root:

    reaper applications/studio_experience/main.rpr
    reaper applications/studio_experience/checks.rpr

The checks cover catalogue shape, profile lookup, graph evidence, state transitions, protected paths, proposal and rollback requirements, human review, accepted learning records and local-only effect validation.

## Native implementation boundary

The current Reaper tree has a C17 DABI64 Desktop Host request/response contract and a catalogue of desktop operation identifiers. The source-level Reaper bindings, trusted IPC transport, authenticated host service, native window manager, display/input adapters, session service and compositor are not yet implemented. The framework records these as not_bound instead of simulating success.

This increment therefore makes the design model executable and validates policy. It does not claim to render windows, change display modes, capture input, save a native session, submit compositor frames or run the six native product GUIs from Reaper.

## Acceptance

- All Reaper-native framework and application checks pass on the compatibility runtime and bytecode VM.
- Each product profile remains owned by its repository-native toolkit and runtime.
- Every verified graph edge has source and regression evidence.
- Reduce Motion and Eco Visuals suppress nonessential UI motion.
- UI work remains outside execution, benchmark and DSP critical paths.
- External effects remain capability-gated and local-only by default.
- Every proposed source change includes acceptance tests, rollback and a human review trail.
- DABI64 source bindings and host adapters receive separate ABI, authorization and native integration tests before being marked implemented.
