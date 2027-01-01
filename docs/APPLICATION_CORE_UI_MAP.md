# Reaper — Application Core & UI Reachability Map

## Product boundary

**One product:** Reaper Studio.  
**Language:** **Reaper** (exact spelling).  
**Canonical interactive entry:** `reaper-studio`.  
**Native shell:** C11 Win32 host in `studio/native/win32_main.c`, backed by the Reaper UI policy and language services.

Reaper Studio is a modular monolith. Editors, language services, target packs, debugger, formatters and embedded workbenches are internal modules—not independently maintained application shells.

## Application kernel

The Studio application kernel owns project/workspace lifecycle, service and command registration, capability/scope checks, task execution/cancellation, diagnostics routing, settings, document state and build receipts. Compiler/runtime semantics stay in the language core.

## Module-to-UI map

| Module | Main UI destination | Required reachable actions |
|---|---|---|
| Project and source | Project Explorer / Editor | Create/open/save projects and navigate source files |
| Syntax and semantics | Language panel | Inspect tokens, syntax tree and semantic diagnostics |
| FlowIR and verifier | IR / Verification | View canonical typed FlowIR, effects and verification results |
| Compiler and targets | Build | Select target, compile, inspect ABI/object output and build receipt |
| Diagnostics and code actions | Problems | Filter diagnostics, navigate locations and apply valid quick fixes |
| LSP / DAP | Language Services / Debug | Inspect service state, start/debug sessions and view protocol diagnostics |
| Formatting and refactoring | Edit / Refactor | Format, apply safe code actions and preview changes |
| Embedded workbenches | Workbenches | Open RPR Files, Polyglot, Native Workbench, ImageForge and owned portfolio tools |

## Reachability contract

Each public compiler, runtime, project, editor and tooling operation must be registered once and appear in the appropriate menu, command palette or workbench page. UI commands call the same application/compiler facade as CLI, LSP and DAP adapters. Every build/run result must include a completed engine receipt; the UI cannot synthesize success.

## Native and language rules

- Keep the shipped desktop UI native Win32; do not introduce WebView, HTML, CSS or JavaScript runtime dependencies.
- Keep one grammar, semantic implementation, compiler facade, canonical FlowIR and verifier boundary.
- Keep capability and scope checks in the command path, not only in button enablement.
- Keep Hyter as the framework-unifier/builder identity; do not confuse it with Reaper or the Workframe catalog.

## Completion gate

Enumerate all exported commands, compiler services, LSP/DAP operations and workbench tools. Each implemented function must have a discoverable UI route, permission state, input/result/error presentation and test. Verify source editing, large files, cancelled builds, stale diagnostics, project recovery, keyboard navigation, high-DPI layout and CMake presets.