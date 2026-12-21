# Reaper Studio — Native UI/UX Standard 2026

## Product surface
Reaper is a programming language and Reaper Studio is its local IDE. The existing Tkinter desktop (reaper/desktop.py) is canonical. Preserve the compiler/runtime boundary: the interface displays state and dispatches commands; the language engine remains UI-independent.

## Visual system — IVHS Triad 22
Use Bright Ivory (#FCFBF7) and white (#FFFFFF) for the workspace chrome, Pitch Black (#0A0A0A) for text, Iron Fog (#4A4A4A) for secondary labels, Silver Hairline (#D4D4D4) for dividers and Solar Punch (#FFE600) for primary actions, active tabs and focus accents. Yellow always carries black text. Keep editor/source surfaces deliberately dark where syntax readability benefits; use a stable black code canvas with white text, clear token colours, yellow caret/selection and visible line/diagnostic markers. Do not recolor syntax semantics to match the brand.

## Information architecture
- Project explorer and recent work.
- Editor with tabs, line/column status, unsaved state and zoom.
- Run/build/compile controls with explicit target and configuration.
- Diagnostics with stable codes, severity labels and jump-to-source.
- Debugger with explicit paused/running state, step controls and variable inspection.
- IR/conformance inspectors and plugin/settings panels.

## Interaction contract
- Preserve Ctrl+S, Ctrl+O, Ctrl+F, Ctrl+G, undo/redo and command palette.
- Never imply a compile/run/debug action has started before the worker accepts it; report queued/running/succeeded/failed/cancelled distinctly.
- Stale worker results must not overwrite a newer editor revision.
- Destructive or external actions require a preview and confirmation.
- Keyboard focus, editor zoom, DPI awareness, reduced motion and accessibility names are first-class.

## Native implementation
Continue with Python + Tkinter/ttk. Retain the existing MotionController, ui_theme semantic adapter and queue-based worker execution. No browser UI and no compiler dependency on GUI libraries.

## Acceptance checks
Run Python compile checks and relevant CLI/compiler/debugger tests; verify light/dark palettes, 4.5:1 body contrast, 200% zoom, keyboard navigation, worker cancellation and stale-result rejection.
