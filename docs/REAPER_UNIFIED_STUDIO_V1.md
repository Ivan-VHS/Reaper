# Clo Reaper Studio — one-window desktop application

## Single application boundary

reaper-studio is the only top-level Reaper desktop application. It owns the single Tk root, global menu, toolbar, status bar, theme, command palette, keyboard shortcuts, and close / unsaved-work lifecycle.

Every IDE and Studio surface is an embeddable page inside that root. No internal tool page creates a tk.Toplevel, another tk.Tk root, or a second application shell. Standalone GUI entry points delegate back to ReaperStudio and select their page.

## Main navigation

The main window has three persistent groups with nested pages. Switching a tool changes the selected page; it does not launch another window.

| Group | Embedded pages |
|---|---|
| Workspace | IDE Editor, multi-document RPR Files, Native Studio Workbench, Portfolio Workspace, Polyglot Studio |
| Design | UI/UX Builder, RGUI Designer, Native UI Builder, AST-backed UI Builder, validated UI/UX Manifest Preview |
| Tools | Adapter Registry, Internal Products, Motion / Accessibility, Command Palette, VHS-66, Joystick Authoring, Reaper Retro, ImageForge Studio |

The global command palette (Ctrl+K) and autocomplete are embedded in the app. Toasts use the shared status strip.

## Shared services and source ownership

- Reaper remains the canonical language, parser, type checker, formatter, runtime and debugger owner.
- Native Workbench reads and analyzes the active IDE buffer; it does not create another document or compiler pipeline.
- RPR Files is a multi-document editor hosted as an in-app page and uses the canonical Reaper parser, type checker, formatter and safe-save implementation.
- AST UI Builder edits the current IDE .rpr buffer. UI/UX Builder, RGUI Designer and Native UI Builder retain their typed project models, but their views remain embedded.
- Polyglot Studio reuses the same root and global command palette while retaining repository-fleet buffers, language adapters, Git actions and LSP/DAP sessions. Those sessions are services, not GUI windows.
- ImageForge Studio reuses the same root while local inference runs in a worker thread.
- UI/UX Manifest Runner mounts through the same Design page; its CLI run mode also delegates to ReaperStudio.
- Portfolio, joystick and retro workbenches are in-app pages with explicit timer, worker and resource close hooks.

## Adapter maturity

StudioAdapterRegistry contains stable IDs, category, description, maturity and optional in-process dispatch:
- integrated: opens a page or action inside the one Clo Reaper Studio root;
- protocol: a separate stdio endpoint such as reaper-lsp or reaper-dap; it serves clients but creates no GUI;
- partial: a visible implementation boundary, not a competing desktop host.

The partial native C17 shell remains an implementation path, not a second GUI.

## Window and shutdown invariant

tests/test_studio_single_window.py enforces the one-window contract. It scans integrated UI modules and fails if they instantiate tk.Toplevel or another tk.Tk root.

On shutdown, Clo Reaper Studio asks about unsaved IDE, RPR, UI/UX, RGUI and Native UI documents; stops Node, LSP and DAP sessions; cancels timers; releases editor/workbench bindings; and closes the single root only after the user accepts.

## Verification

~~~sh
python -m unittest tests.test_studio_single_window tests.test_studio_adapters tests.test_studio_native -v
python -m compileall -q reaper tests
python -m unittest discover -s tests -v
~~~

The source-level no-secondary-window invariant is testable headlessly. Final interactive acceptance still requires the desktop workflow to launch Windows, macOS and Linux packages and exercise page navigation, unsaved prompts, long-running generation, and LSP/DAP shutdown paths.
