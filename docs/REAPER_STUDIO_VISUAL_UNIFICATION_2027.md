# Reaper Studio — Visual Unification 2027

## Scope

This adapter covers the native Tk Studio and every in-process auxiliary surface: project explorer, editor, diagnostics, AST and capability inspectors, run output, debugger panes, command palette, plugin/capability browser, UI/UX Builder, VHS-66 browser, file dialogs and settings views.

## Appearance contract

- Default Studio appearance: **Mora** — Obsidian `#050505`, Carbon `#101010`, Graphite `#181818`, Chalk `#FFFFFF`, Ash `#D7D7D2`, Iron `#343434`, Signal Yellow `#FFE600`.
- Yellow is reserved for active navigation, primary actions, insertion/focus, selection emphasis and key metadata. Error and success states retain distinct semantic labels and supporting colours.
- Editor text, source paths, diagnostics and measurements use local monospace fonts; navigation and explanatory copy use local system UI fonts.
- The application theme is installed at the root and shared through ttk styles and Tk option defaults so later auxiliary windows inherit the same surface and control tokens.
- The UI/UX Builder opens with the Mora palette; saved projects retain their selected theme and token values.
- Reduced motion and keyboard navigation remain first-class; the theme layer does not alter Reaper parsing, runtime, diagnostics, DAP/LSP, or execution semantics.

## Screen map

| Surface | Visual treatment |
|---|---|
| Studio shell | Persistent product header, high-contrast menus, compact toolbar, clear status strip |
| Project explorer | Quiet graphite tree, yellow active row and focused path |
| Editor | Large source canvas, readable line numbers, restrained syntax accents, clear insertion/focus |
| Diagnostics / AST / capabilities | Dense evidence tables with clear severity labels, stable columns and selected-row contrast |
| Run output / debugger | Separate output and state panes; running, paused, completed, stopped and failed labels remain explicit |
| Command palette | Keyboard-first searchable list with one highlighted command |
| VHS-66 browser | Search/filter row, scannable capability table, evidence detail pane and disabled actions for unavailable features |
| UI/UX Builder | Canvas, component registry, property inspector and validation pane with Mora defaults |
| File / settings / About dialogs | Shared graphite controls, consistent spacing, visible focus and neutral destructive-action separation |

The same visual tokens are used by every app-owned window. Native operating-system file chooser chrome remains platform-owned where Reaper intentionally uses the OS dialog API.
