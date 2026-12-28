# Reaper Studio — unified desktop application v1

## Product boundary

Reaper remains the language, compiler toolchain and runtime. Reaper Studio is the single primary desktop application. The installed entry point remains:

~~~sh
reaper-studio
~~~

This change consolidates first-party Reaper IDE and Studio adapters in one native Tk desktop shell. It does not introduce another parser, compiler, runtime, document store or language semantics.

## Unified workspace

The main window has three persistent workspace tabs:

| Tab | Responsibility | Existing owner |
|---|---|---|
| IDE · Editor | .rpr source editing, project tree, syntax coloring, language service, check/run/debug, output and breakpoints | reaper.desktop.ReaperStudio |
| Studio · Workbench | Canonical AST inspection, Program Flow, Quality Forge, theme inspection and safe source export | reaper.studio_native.NativeStudioWorkbench |
| Adapters | Searchable registry, integration maturity and dispatch into the existing first-party tools | reaper.studio_adapters.StudioAdapterRegistry |

The Native Workbench is mounted into the Studio tab and reads the same active editor buffer. It does not open a second document or create a second compiler pipeline. UI/UX Builder and RGUI Designer remain focused native tool windows launched from the same application shell.

Ctrl+Alt+W selects the Studio Workbench. Ctrl+K opens the shared command palette. The toolbar and Workspace menu switch between the three views.

## Adapter registry

StudioAdapterRegistry owns stable IDs, labels, categories, descriptions, maturity and optional in-process handlers. The catalogue distinguishes:
- integrated: callable in-process adapter already mounted in Reaper Studio;
- protocol: separate CLI/stdio endpoint such as reaper-lsp or reaper-dap;
- partial: a known incomplete implementation that is visible but not presented as an equivalent replacement.

Entries without a handler are inspectable and searchable but cannot be dispatched. This prevents a catalogue row from becoming a fake button.

The initial catalog registers the IDE/editor, multi-document RPR File Editor, language service, runtime debugger, Native Workbench, UI/UX Builder, RGUI Designer, plugin catalog, Embedded C workbench, and NOO TAH diagnostics. LSP/DAP stdio servers and the partial native C17 shell are visible with their actual integration boundaries.

## Deliberately separate products and boundaries

- reaper-polyglot-studio remains a repository-federation IDE for multiple independent projects and toolchains. It is not a second Reaper compiler adapter and is not embedded into the language IDE.
- The native C17 shell remains a partial alternative host. It does not replace the existing desktop shell until the editor, DAP, visual workbench, build/run, accessibility and platform parity gates are demonstrated.
- Compiler semantics stay in the canonical Reaper frontend/runtime. The UI thread never runs programs or builds; existing worker and debugger paths remain authoritative.
- Opening a workspace does not run source or project commands automatically. Existing explicit execution and capability boundaries remain unchanged.

## Verification

Run focused checks:

~~~sh
python -m unittest tests.test_studio_adapters tests.test_studio_native -v
python -m compileall -q reaper tests
python -m unittest discover -s tests -v
~~~

The adapter registry tests cover deterministic ordering, search, duplicate rejection, maturity validation and dispatch boundaries. The native desktop integration still requires a Windows/macOS/Linux GUI smoke test in a display-capable environment; no platform parity claim is implied by the shared shell.
