# Clo Reaper Studio — Native Workbench

**Implementation:** `reaper/studio_native.py`  
**Host:** existing Tkinter Clo Reaper Studio desktop application  
**Access:** Clo Reaper Studio → Workspace → Studio Workbench (same application window).

The workbench is a native Tk surface mounted inside the Studio · Workbench tab and linked to the active Clo Reaper Studio editor. It can still run in a standalone Toplevel when hosted directly for compatibility. It is not a WebView and does not add a second parser or interpreter. Source edits remain owned by the existing editor; analysis is obtained from `reaper.parser.parse` and `reaper.typecheck.TypeChecker`.

## Function mapping from the supplied Clo Reaper Studio mockup

| Mockup capability | Native implementation | Boundary |
|---|---|---|
| File/project explorer | Reuses the existing project root and bounded `iter_project_entries` traversal | The current editor remains single-document; this addition does not claim multi-tab editing |
| New/open/save and history | Delegates file operations to ReaperStudio; existing Tk Text undo/redo remains authoritative | No duplicate document store |
| Code snippets | Native palette inserts canonical Reaper constructs (`make`, `craft`, `emit`, `::`) into the active editor | No synthetic UI DSL is introduced |
| Format | Calls `reaper.formatter.format_document` | Formatter normalizes indentation/whitespace; it does not rewrite tokens |
| Code ↔ visual structure | Refresh parses the active buffer and renders the actual canonical AST | AST tree and Inspector are deliberately read-only |
| Layers and Inspector | Bounded AST tree, selected-node JSON view, source coordinates and source excerpt | No guessed AST properties or mutable fake widgets |
| UX Flow | Shows top-level source order and actual `::` pipeline sites | This is a source-flow view, not a hard-coded web route simulator |
| Quality Forge | Canonical parse/type diagnostics plus active theme text-contrast measurements | No fabricated 60 FPS, responsive-screen, or touch-target pass claims |
| Terminal / Problems / Events | Displays real checks, exports, editor/runtime requests and normalized compiler diagnostics | Runtime execution remains in the existing worker/debugger paths |
| Design tokens and themes | Inspects the active native palette and measures text-role contrast | Theme values remain owned by `reaper.ui_theme` |
| Export .rpr | Writes the active editor buffer as UTF-8 source | Does not assume the current file is saved |
| AST / UI schema JSON | Writes a bounded JSON projection of the canonical AST | The schema is an inspection artifact, not an alternative language AST |
| Standalone HTML | Writes an escaped, read-only HTML source viewer | It does not compile or run a Reaper application |
| Build / release | Creates a bounded ZIP containing source files and a SHA-256 manifest | Source archive only; not a native executable or compiled application bundle |

## Native UI Builder

The separate **UI Builder** action in the Native Workbench opens a Tk-native component editor backed by the versioned `reaper-studio-ui/v1` JSON document. It provides a component catalog, stable-ID layer tree, add/remove/reorder operations, a property inspector, native interactive preview controls, RU/UK/EN labels, Desktop/Tablet/Mobile widths, light/dark preview, zoom, grid, form-state validation and a measured preview-refresh duration.

The document schema remains separate from `.rpr` source. The builder does not claim that `screen`, `canvas.layout`, `input.text`, `slider.number`, `select.list`, `switch.toggle` or `quality.check` are accepted Reaper-language constructs. Form submission validates and updates a local draft; it does not call an imaginary API. UI documents are bounded to 512 KiB and 250 components, component IDs are unique, component types are allow-listed, and symlinked source documents are rejected.

## Deliberate non-porting of prototype-only behavior

The supplied HTML contains an AudioProfile demonstration with hard-coded profile values, a fake `/api/profiles` endpoint, manually switchable Online/Offline/500 states, a simulated sync queue, canned UX routes, and hard-coded 60 FPS / accessibility results. These do not represent Reaper language services or an available server/runtime contract. The native workbench therefore shows local workspace state instead of claiming cloud sync, derives flow from the parsed source instead of simulating routes, and reports only measured parser/type/theme results.

Likewise, `screen`, `canvas.layout`, `input.text`, `slider.number`, `switch.toggle`, `quality.check` and the other HTML mockup declarations are not silently added to Reaper grammar. The workbench is a Reaper IDE surface, not an unimplemented UI-framework runtime.

## Bounds and safety

- AST inspection is refused above 256 KiB of UTF-8 source.
- AST JSON is bounded to 4,000 nodes and 40 levels by default.
- Project enumeration is bounded and does not follow symlinks; generated and hidden directories are excluded by the existing project walker.
- Source ZIP output is limited to 2,000 files and 32 MiB, includes source extensions only, and overlays the current unsaved buffer.
- HTML output escapes source content and must be treated as a source viewer, not an application bundle.
- All execution and debugger control delegates to the existing Reaper runtime/debugger. No source is executed by opening a project or refreshing the AST.

## Verification

Run:

```sh
python -m unittest tests.test_studio_native -v
python -m unittest discover -s tests -v
```

A workbench control is considered implemented only when it calls an existing service or the bounded helper documented above. Unsupported compilation, project synchronization, and UI-DSL rendering remain explicit limitations.
