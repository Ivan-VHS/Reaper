# Reaper Studio Native Shell v1

**Repository:** Ivan-VHS/Reaper  
**Implementation:** C17 shell contract and Windows Win32 application  
**Design profile:** Mora Noir, dark workspace, opaque high-contrast editor, white text, restrained amber and blue actions  
**Runtime boundary:** Existing Reaper reference runtime; this shell does not claim full native compiler parity.

## 1. Purpose

This increment adds a real native desktop host alongside the existing Python/Tk Studio. The Windows application uses Win32 windows, common controls, Rich Edit, native file dialogs and child-process pipes. The C17 shell core owns a bounded command catalogue, page/action/capability decisions, stale-worker result rejection and responsive pane layout calculations.

The application is not an HTML wrapper and does not load the supplied browser prototype. The editor, project-file selection, UTF-8 source loading and saving, undo/redo controls, output surface, syntax check and program execution are native host operations.

## 2. Implemented native behavior

| Capability | Native behavior | Evidence boundary |
|---|---|---|
| Desktop shell | Win32 top-level window, native toolbar, bounded project tree, source editor, inspector, output panel and status line | Project folder picker and static recursive index; no filesystem watcher/incremental refresh yet |
| Design | Dark Mora surfaces, white text, amber primary action, blue check action, high-contrast opaque editor/output | No blur or parallax over source text |
| Responsive layout | Wide, medium and narrow pane plans; inspector and project tree collapse at smaller widths | Shared C17 breakpoint logic and tests |
| Source files | Open .rpr/.most from native file dialog or project tree, validate UTF-8, cap source at 16 MiB, save using a flushed temporary file and replace operation | Windows native filesystem APIs; double-click tree navigation protects unsaved source |
| Editor | Native Rich Edit control with text selection, keyboard input, undo and redo | Edit history is provided by Rich Edit, not simulated |
| Syntax highlighting | Reaper C lexer colors keywords, strings, numbers, operators and line comments; UTF-8 byte spans are mapped to UTF-16 Rich Edit ranges | Debounced, 180 ms refresh and 256 KiB source budget; larger files remain plain-text rather than blocking the UI |
| Formatter | Native C17 formatter uses the Reaper lexer, preserves token text/order, normalizes line indentation and trailing whitespace, protects strings from brace interpretation | Input capped at 2 MiB, output capped at 16 MiB, nesting capped at 128; output is replaceable as one Rich Edit undo unit |
| Syntax check | Launches python -m reaper --check <file> for parsing and static type analysis, then streams child stdout/stderr into the output panel | Uses the installed Reaper reference runtime |
| Run | Launches python -m reaper --engine vm <file> and streams actual VM output and exit status | Uses the installed Reaper reference runtime |
| Background results | Worker runs outside the UI thread; output is bounded and editor revisions are tracked; Stop signals cancellation, terminates the runtime process and releases worker handles before shutdown | Closing the app during execution requests cancellation and closes only after the worker has reported completion |
| Command policy | Page/action allowlist, explicit capability match, session scope and confirmation gate for mutating actions | Unit-tested C17 policy; this is not an OS security boundary |
| Command search | Reuses the existing deterministic native command-ranking implementation | Search ranks commands and never executes them |
| Project explorer | Native folder picker and bounded recursive tree; double-click opens source files or expands folders | Static snapshot (4 levels / 2000 entries); excludes hidden/system/reparse entries and common generated folders |

Set REAPER_PYTHON to the full path of the Python executable when python.exe is not available on PATH. The native host expects the Reaper Python package to be installed in that interpreter.

## 3. Explicitly not claimed in v1

The existing reaper-c C17 executable is a partial compiler track and is not yet a feature-equivalent native implementation of the full Reaper language. The native shell therefore labels its execution backend as the **Reaper reference runtime**. It does not route arbitrary modules through the expression-only native reaper-c path or report a native AOT build when no such build has occurred.

The native formatter currently implements bounded token-aware indentation and whitespace normalization; full formatter parity and broad malformed-source conformance remain to be established. The project tree is a bounded snapshot rather than a live file-system index; file watchers and incremental refresh remain future work. Stop currently terminates the Reaper runtime child process; process-tree job containment for arbitrary subprocesses spawned by user programs remains a separate hardening gate. The following prototype-level capabilities are not yet native in this increment: visual UI builder/canvas, widget AST editing, UX Flow graph editor, Quality Forge autofix, plugin-authoring workbench, full project directory indexing, a DAP client/debug panes, native compiler pipeline inspection, export/package wizard, network/offline queue and cross-device features. They must be integrated against their existing contracts and real service APIs in later increments; no placeholder buttons are exposed for them here.

The current shell is Windows-native. Other platforms continue using the existing reaper-studio Python/Tk application until a platform-specific native host is delivered and verified.

## 4. Build and verify

From the repository root:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON
    cmake --build build --config Release --target reaper-studio-native reaper-studio-shell-tests
    ctest --test-dir build -C Release --output-on-failure -R native-studio-shell-contract

On non-Windows hosts, the portable reaper_studio_native library and its C test target are available; the Win32 application target is intentionally omitted.

## 5. Next implementation gates

1. Complete the native DAP client for launch, breakpoints, stack/scopes, continue, step and stop against reaper.dap.
2. Add file-system watching, incremental project-tree refresh, explicit project filters and deterministic ordering.
3. Add Windows Job Object containment and verify cancellation of runtimes that spawn descendant processes.
4. Verify native formatter output and malformed-source behavior against the Python reference formatter fixtures.
5. Add native diagnostic navigation and filtering using stable diagnostic codes/source spans.
6. Connect the UI builder to Reaper's existing Studio Experience and dimension-constructor contracts.
7. Add a real component tree, inspector editing, canvas layout, preview state and deterministic .rpr serialization.
8. Port UX Flow and Quality Forge as real contract-backed workbenches, with explicit per-check evidence.
9. Add a real local plugin lifecycle and permission surface; do not imply that inspection activates a plugin.
10. Add a native build/export pipeline only after C17 backend coverage supports the requested project target.
11. Run Windows accessibility, keyboard, high-DPI, large-project and full runtime regression tests before replacing the Python/Tk fallback.
