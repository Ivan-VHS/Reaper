# REAPER IDE and language tooling

## Implemented protocol slice

Two dependency-free stdio services are included:

- **LSP:** initialize/shutdown, UTF-16 incremental document changes, version checks, parser and tolerant-structure diagnostics, background symbol indexing, fuzzy completion, hover, definition/reference lookup, rename edits, document symbols and bounded delimiter quick fixes. Quick fixes only remove one unmatched closing delimiter or close one unambiguous unfinished opener; ambiguous edits are not offered.
- **DAP:** launch a trusted local .rpr file, line breakpoints, continue/next/step-in, stack frame, local-variable inspection and termination. It reuses the existing RuntimeDebugger statement-boundary hook.

Run from the repository root:

```sh
python -m reaper lsp
python -m reaper dap
python -m unittest tests.test_ide_protocols -v
```

Both services use Content-Length framed JSON-RPC over stdin/stdout. Stdout is reserved for protocol frames.

## Capability and maturity

| Capability | State | Contract |
|---|---|---|
| LSP transport | Implemented | JSON-RPC 2.0, Content-Length framing |
| Parser diagnostics | Implemented | Existing REAPER lexer/parser; no second grammar |
| Completion / hover | Implemented | Canonical keywords, aliases and bounded built-ins; exception syntax has dedicated hover help |
| Definition / references | Partial — open workspace | Cross-open-document lexical index; ambiguous bindings remain explicit |
| Rename | Basic | Current-document lexical edits; not a semantic refactor |
| Workspace symbols | Partial — open workspace | Cached declarations from open documents only |
| Document symbols | Basic | Indexed make, vary, craft and supported type declarations |
| Source coordinates | Implemented | Code-point / UTF-8 / LSP UTF-16 conversion with a native C17 index |
| DAP transport | Implemented | Framed request/response/events |
| Breakpoints and stepping | Implemented | Statement-boundary debugger; next and step-in share granularity |
| Stack and locals | Implemented | Existing runtime debugger snapshots |
| Studio local code assistant | Implemented, bounded local recipes | Canonical parser/type checker, symbol index, formatter, verified Reaper-function recipes and explicit insert/save |
| Conditional breakpoints / evaluate / step-out | Not implemented | Not advertised as supported |
| Local inferred-type diagnostics | Partial — integrated | Shared AST checker feeds Studio, `reaper --check` and LSP; unresolved module/host values remain `Any` |
| Native C17 language service | Partial — source index | C17 UTF-8 validation and byte / UTF-16 conversion; semantic/LSP parity is not implied |
| Coverage, profiler UI, test explorer, integrated Git UI | Planned | Requires stable data contracts |

## GENREFLOW editor integration

The VS Code extension under `editors/vscode/` registers `.gen` with the distinct `genreflow` language id and a dedicated TextMate grammar. It highlights genre/composition declarations, timing units, musical roles, mode names, seeds and stream operators. The existing Reaper/MOST contribution retains `.rpr` and `.most`; no extension ownership is changed. This first integration is syntax-only: the current Reaper LSP/DAP services remain Reaper-language services and do not yet provide GENREFLOW-aware semantic completion, diagnostics, navigation or debugging.

## Reaper Studio editor integration

The Windows Studio editor also reuses the canonical `LanguageService` directly:

- **Ctrl+Space** opens local completion for REAPER keywords, built-ins and symbols in the current document. The exception keywords `attempt`, `recover`, `finally`, `throw` and their exact МОСТ aliases are included.
- Hover help describes the structured exception-handling keywords.
- **F12** navigates to a declaration in that document.
- **Find references** highlights lexical occurrences and lists their line/column positions.
- **Ctrl+Shift+R** renames lexical occurrences in the current document after a confirmation prompt.
- **Ctrl+K** opens the existing command palette; **Ctrl+Alt+K** opens the VHS-66 capability browser.

F12, Find references and workspace-symbol search can inspect all currently open buffers (up to 512 documents and 8 million characters). The LSP workspace-symbol, definition and references handlers use a shared cached open-buffer index. Results remain lexical: duplicate declarations, shadowing and overloads are not resolved semantically; unopened files are not crawled; rename is not cross-file or AST-safe. Rename remains limited to the current document. JavaScript files continue to use NOO TAH rather than the REAPER language completion service. The CODEX-66 catalogue labels each feature as implemented, partial, planned or unsupported and exports a versioned JSON snapshot; exporting does not activate any feature.

## Architecture

```text
VS Code / REAPER Studio
   | LSP JSON-RPC                    | DAP JSON-RPC
   v                                 v
reaper.lsp                        reaper.dap
   |                                 |
lexer + parser                    RuntimeDebugger
   |                                 |
parser diagnostics                Interpreter
   +---------------+-----------------+
                   |
             REAPER language core
```

LSP advertises only implemented handlers. Document edits use UTF-16 positions and monotonically increasing versions; stale edits are rejected. A cancellable background analysis publishes only results for the current snapshot. The shared source-coordinate layer keeps Python code-point offsets, UTF-8 byte offsets and LSP UTF-16 coordinates separate. The C17 source-index leaf validates UTF-8 and converts byte offsets to/from LSP positions for native hosts. The open-workspace index reuses current document analyses and supports cross-buffer declarations and lexical occurrences; it is not a substitute for a SymbolId-based resolver. The conservative type checker runs over the canonical AST and publishes local diagnostics through LSP and Studio; cross-file semantic resolution, disk crawling, full source annotations and AST refactoring remain future work. DAP does not evaluate arbitrary host-language expressions or create an OS sandbox. Launch only trusted local programs.

## Design constraints

- REAPER owns syntax and semantics; MOST aliases come from the canonical lexer.
- Python is the compatibility oracle. Native C17 parity is not implied.
- IDE features grant no hidden filesystem, network, shell, FFI or hardware permission.
- Protocol stdout is machine-only; logs belong on stderr.
- A capability is shipped only when its handler and regression tests exist.


## Reaper Studio visual UI Builder

Reaper Studio includes an AST-backed visual Builder for declarative screen descriptions stored in an ordinary `.rpr` file. Open it from **UI/UX Builder** or press **Ctrl+Shift+B**. Its component tree, canvas selection, basic property inspector and add/reorder/delete actions edit a top-level `make ui := { ... }` declaration; a validated edit updates only that source range in the editor buffer. The main IDE remains responsible for saving the file.

The v1 model and schema are documented in [REAPER_UI_BUILDER_V1.md](REAPER_UI_BUILDER_V1.md). The Builder currently supports containers, text, buttons, inputs, checkboxes, sliders and spacers. The preview offers nominal desktop/tablet/mobile widths but is a Tk canvas approximation, not a production layout engine. Code-to-canvas refresh is explicit rather than live. UI controls are design data and do not yet execute application actions.

ReaperUXFlow, ReaperDataUI and ReaperQualityForge are not represented as implemented services: route graphs, runtime data binding/offline simulation, automated contrast/touch/localization analysis and native rendering remain separate workstreams. The Builder must continue to report those gaps rather than presenting visual controls as working features.

## Reaper Chat integration

Reaper Chat is a Studio window opened from **Инструменты → Reaper Chat** or **Ctrl+Alt+I**. It is local-only: no provider endpoint, HTTP client, API key, external model or internet permission is present in the feature.

The local pipeline routes the request by deterministic intent rules, optionally analyzes the current editor selection (or document) through the existing language service, and uses the canonical Reaper parser, type checker, symbol index and formatter. A small set of versioned source recipes can generate supported Reaper functions; every generated fragment is parsed and type-checked before it appears in the code preview. The user can insert it into the selected editor range, replace the full buffer after confirmation, or save it as a new file.

This is a bounded local coding workbench with an embedded RVoid Code v1 model. RVoid has a lossless source tokenizer, a trainable three-token-context next-token model, a local Naive Bayes intent classifier, bounded local project training and SHA-256-verified JSON model artifacts. The user can train it from the Studio chat and use it to continue a source prefix; the completed text is validated by Parser and TypeChecker before preview.

RVoid Code v1 is a statistical source model, not a decoder-only Transformer. The repository still lacks full Transformer tensor execution, trained neural Transformer weights, production tokenizer and robust natural-language-to-arbitrary-code synthesis. Reaper AI Primitives v1 and Neural Systems v1 provide deterministic numerical primitives and dense-network inference/training, but this repository does not yet ship trained RVoid Code weights, a production tokenizer, Transformer tensor runtime or autoregressive decoder. Unsupported requests are surfaced as unsupported rather than answered with fake implementations. The assistant does not execute generated code. See [Reaper Chat mode v1](REAPER_CHAT_MODE_V1.md).

## Systems and hardware workspace roadmap

Reaper Studio is being reoriented around firmware and systems projects. The existing editor, command palette, LSP and DAP remain the current desktop foundation. A Systems / Hardware menu and command-palette action now show the bundled MCU profiles and the exact hardware-access boundary; the deeper hardware panels below remain roadmap capabilities unless explicitly marked otherwise.

| Workspace area | Intended behavior | Maturity |
|---|---|---|
| Target and board profiles | Executable Reaper target tuple with triple, CPU features, ABI, toolchain fingerprint and memory regions | implemented contract; no target-qualified backend claim |
| Hardware manifest | Typed peripheral/register descriptors with address space, width, endian, reset value, access and capability policy | implemented Reaper validation; no physical mapping |
| Memory map | Flash/SRAM/ROM/MMIO/reserved/DMA ranges, section placement and overlap diagnostics | implemented Reaper validation |
| Compiler inspector | Typed inspection-IR projection, CFG leaders, ownership/effect annotations, source spans and artifact metadata | implemented inspection contract; not native backend output |
| Resource budgets | Stack, heap, static sections, interrupt stack and DMA ceilings versus measured usage | implemented Reaper validation |
| Simulator and debugger | Shell-free fake-bus/QEMU launch plans and captured register/memory snapshot inspection | implemented plan/snapshot contract; no process launch or live probe |
| Hardware authorization | Per-project capability/action policy, adapter identity, privilege mode and preflight audit events | implemented preflight contract; host OS/driver remains authority |
| Hardware overview | MCU profile table and clear available/unsupported hardware status | implemented Studio panel; informational only |
| MMIO descriptor API | checked C descriptors and callback dispatch with fake-bus tests | implemented native C API; no physical mapping |

Do not present target selection, live register inspection, firmware flashing, or physical-device debugging as shipped Studio features until each has a working adapter and automated/manual qualification evidence. The desktop must show when a feature is simulated, delegated to a platform tool, experimental or unavailable.


## Reaper-language hardware workspace contract

The executable v1 contracts live in [HARDWARE_WORKSPACE_V1.md](HARDWARE_WORKSPACE_V1.md) and selfhost/hardware_workspace.rpr. The Reaper source validates target tuples, MCU manifests, memory maps and linker-section placements, resource ceilings, annotated inspection IR, simulator argv plans, captured debugger snapshots, and hardware authorization preflight records. The regression fixtures are Reaper source executed by tests/test_hardware_workspace.py.

The implementation is intentionally not a privileged adapter: it does not map physical addresses, execute QEMU, connect to a debug probe, flash a board, or enforce OS-level authorization. The compiler inspector consumes an explicit inspection interchange rather than claiming that the current native backend emits all typed ownership/effect data. See the contract document for exact data shapes and verification boundaries.


## Cross-platform desktop windowing

Reaper Studio keeps the existing Python/Tkinter desktop shell. The UI layer does not depend on Win32, SWELL or a second native window toolkit.

- Popup placement is computed by the pure geometry contract in `reaper/windowing.py`; it flips and clamps windows against Tk's virtual desktop bounds, including negative monitor origins.
- The command palette uses that contract and restores editor focus after releasing only its own modal grab.
- Windows requests per-monitor DPI awareness before Tk is initialized through `reaper.ui_theme.set_dpi_awareness`. On macOS and Linux, Tk and the active window system remain responsible for native scale handling; the application does not apply a second manual scale factor.
- The C17 `reaper_ui_place_popup` primitive exposes the same bounded placement behavior to native UI hosts without coupling it to a platform API.
- Virtual-root bounds are a portable fallback, not a promise of exact per-monitor work-area insets on every window manager. Platform release qualification still requires smoke tests on actual Windows, macOS and Linux desktop environments.

The implementation deliberately preserves Tkinter as the current UI technology while leaving a narrow geometry contract for future UI adapters.
