# Reaper Studio UI/UX system

**Status:** the Tkinter desktop workbench is implemented. The FractalContext backend contract is implemented; binding it to Studio pointer events and visible cascades remains a separate UI integration step. The language runtime and CLI remain UI-independent.

## Product surface

Reaper Studio is a programming workbench for the MOST/Reaper language. Its core layout is an editor with execution output and debugger context. The interface prioritizes source readability, keyboard access, clear run/check/debug states and fast inspection of variables and call stacks.

## Visual language

- **Platform-aware shell:** use the native Tk theme where available (Windows vista, macOS aqua); use a predictable cross-platform ttk theme elsewhere.
- **Controlled materials:** toolbars, editor, output and debugger views are opaque, stable surfaces. Liquid Glass/Mica is not faked with low-contrast overlays.
- **Light/dark/system modes:** use the View menu. System mode checks the platform appearance when detectable; REAPER_UI_THEME=light or dark can explicitly override it.
- **Editor-first hierarchy:** source text receives the strongest visual priority; output and variables remain secondary, reachable panes.
- **Dense but calm diagnostics:** tables, call stacks and runtime output use consistent row height, spacing and legible monospace typography.

## Platform adaptation

| Environment | UI direction | Implementation boundary |
|---|---|---|
| Windows | Native ttk controls, Sovereign graphite surfaces, gold action/focus states | Tkinter desktop shell |
| macOS | Aqua ttk base in light appearance; high-contrast fallback palette in dark appearance | No claim of full Liquid Glass integration |
| GNOME/Linux | Consistent ttk widgets and Libadwaita-inspired spacing and hierarchy | Not a GTK/Libadwaita application |
| Web dashboards | Not applicable to the editor shell | Metrics belong in dedicated reports, not decorative cards |

## Interaction and accessibility

- Preserve Ctrl+O, Ctrl+S, F5, Shift+F5 and F9 shortcuts.
- Keep Check, Run, Debug, Continue, Step and Stop as distinct operations.
- Make focus, active tabs, selected rows and output states distinguishable without color alone.
- Support long lines, horizontal scrolling, large output and multi-size windows.
- Keep reduced visual noise and stable contrast ahead of blur, glass or animated transitions.

## FractalContext backend contract (v1)

The Python module reaper/context_fractal.py provides the deterministic, UI-independent model for a two-level contextual scene. Its public entry points are ContextFractalEngine.build(), expand() and resolve(), with convenience functions build_context_scene() and expand_context_scene().

### Scene model

1. **Root scene (depth 1)** always contains the four ordered axes: action, relations, transform and state.
2. **Micro-scene (depth 2)** is selected from one root axis and is terminal. Its children are concrete action descriptors; attempting to expand it again raises ContextDepthError.
3. The object adapter supplies a bounded ContextSnapshot: stable ID for the selected object/range, object kind, document revision, selected-text shape and readiness/counter data for local indexes. Supported first-version kinds are text, code, table column, media and generic objects.
4. Text actions adapt to granularity. Word-sized selections expose synonym/register/translation actions; ranges and blocks expose condensation, outlining, claim extraction and tone transformations. Code, table and media contexts have their own action catalogues.

### Preview and action safety

- Preview descriptors are read-only metadata built from the supplied local snapshot (for example, relation/source/history counts or a table-column profile). The backend does not run the action while constructing a preview.
- Resolving a menu selection produces a typed ActionIntent, not an execution. It includes the action/effect, target identity, expected document revision, confirmation requirement, host capabilities and deterministic idempotency key.
- resolve() rechecks the canonical session and child scene, the expected document revision and the active selected-object/range ID. It rejects document edits with StaleContextError and selection changes with StaleContextTargetError, including when the document revision is unchanged. A UI or domain adapter must refresh the scene instead of applying an intent to stale selection state.
- Effects are policy-gated. External effects are denied by default; for example, column export requires both an explicit external-effect allowance and a trusted filesystem.write capability.
- Selected text stays in the in-process session and is not serialized into scenes or action intents. Inputs, counters, object identifiers and per-scene action counts are bounded.

### Integration boundary

This increment implements the backend model and its tests. It does not yet bind right-click/hover events in reaper/desktop.py, draw the cascading panels, implement pointer-trajectory grace periods, or provide the actual handlers for each action. The Studio adapter must keep Tk operations on the UI thread, route long-running work through its existing worker/queue boundary, localize the label_key/description_key values, and treat the returned intent as a request for a separately authorized handler. Hover delays, keyboard traversal, focus semantics and reduced-motion timing belong to that adapter, not to the context engine.

### Verification

Run the focused backend contract tests from the repository root:

~~~sh
python -m unittest discover -s tests -p 'test_context_fractal.py' -v
~~~

These tests cover the four-axis root, exactly two levels, type/granularity adaptation, preview metadata, missing-index and capability gates, stale revisions and selection targets, forged-scene rejection, deterministic intents, bounded input and selection-text non-disclosure. Passing this focused suite does not by itself verify Studio UI integration or the full Reaper test suite.

## Shared visual contract

The shared [Ivan-VHS Technical Atlas Visual System](https://github.com/Ivan-VHS/DAK/blob/main/docs/TECHNICAL_ATLAS_VISUAL_SYSTEM_V1.md) defines semantic colors, spacing, technical labels, opaque surfaces, callout geometry and accessibility rules. Reaper's adapter remains editor-first: source text is dominant, while diagnostics, output, variables and call stack remain secondary but immediately reachable. The Sovereign semantic contract is the default visual grammar. Legacy AETHER-ANAS / white-blue-red appearance presets are retired; the accessible light variant uses the same gold action and status semantics as the dark variant.

The interface standard is presentation-only. It does not define the language, alter parser/compiler/runtime semantics or change execution permissions.

## Related repositories

- [Pytyliki processor workstation](https://github.com/Ivan-VHS/Pytyliki/blob/main/docs/UI_UX_SYSTEM.md)
- [OPlague driver workbench](https://github.com/Ivan-VHS/OPlague/blob/main/docs/UI_UX_SYSTEM.md)

## Validation checklist

- System, light and dark modes apply without changing parser/runtime behavior.
- Source editing, output, variable inspection and call-stack navigation remain intact.
- Keyboard shortcuts continue to invoke their original commands.
- Text and selection remain readable in both palettes.

## Stage 0.5 — Product Experience

The lifecycle vocabulary is defined by the [Product Stage Naming Standard](https://github.com/Ivan-VHS/DAK/blob/main/docs/STAGE_NAMING_STANDARD.md). The shared interaction and accessibility foundation is [DAK UI/UX Foundation — Stage 0.1](https://github.com/Ivan-VHS/DAK/blob/main/docs/UI_UX_STAGE_0_1.md); Reaper's toolkit-specific implementation notes are in [Reaper UI/UX Profile — Stage 0.5](UI_UX_PROFILE_STAGE_0_5.md). Theme palettes now expose semantic Success/Warning/Error/Info roles and are rejected when required WCAG AA text pairs fall below 4.5:1. Automated checks cover every supported palette. Full keyboard walkthrough, 200% scaling and long-session ergonomics remain release-level manual checks.

## UI/UX 2026 convergence

See [UI_UX_2026_CONVERGENCE.md](UI_UX_2026_CONVERGENCE.md) for semantic tokens, accessibility targets, responsive behavior and motion budgets. Existing Reaper editor and atmospheric theme profiles remain supported.

## Dak desktop visual refinement

The Studio shell uses the Sovereign graphite/white structure and gold identity accent. The code editor, syntax tokens, caret, selection and line-number gutter derive from the active Sovereign light/dark palette; no legacy cobalt/blue identity band or fixed light-theme labels may leak into dark mode. Keep the editor the primary surface and retain all keyboard shortcuts and runtime behavior.
