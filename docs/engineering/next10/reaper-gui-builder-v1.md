# NEXT-10 — Reaper GUI Builder v1

**Task:** \`reaper-gui-builder-v1\`  
**Repository:** \`Ivan-VHS/Reaper\`  
**Last updated:** 2026-12-11  
**Execution mode:** rolling forecast; statuses reflect this branch only.

| # | Stage / outcome | Reason and dependency | Acceptance gate | Risk / contingency | Confidence | Status |
|---|---|---|---|---|---|---|
| 1 | Inspect repository rules, ownership and existing UI geometry | Required before creating a second UI core | AGENTS, workstream map, language profile and ui_extent inspected | Reuse ui_extent where possible | High | Verified |
| 2 | Define bounded component/document contract | Establish stable ABI before editor work | Public header defines IDs, caps, templates, node and layout types | Keep fixed-capacity limits explicit | High | Implemented |
| 3 | Implement catalogue, validation and layout resolver | First executable vertical slice | C17 library compiles; validation and all six layout tests pass | Reduce to directly supported algorithms if a layout fails | Medium | In progress |
| 4 | Add schema and Reaper policy surface | Make documents and privileged actions explicit | JSON Schema validates sample; Reaper policy tests pass | DSL runtime maturity may constrain syntax | Medium | Implemented |
| 5 | Integrate native target and regression suite | Catch compiler, linkage and CMake drift | CMake configure/build plus focused CTest succeeds | Check target link order and platform math library | Medium | In progress |
| 6 | Add component event/state contract | Needed before a live interaction surface | Typed event IDs, transition rules and negative tests | Keep dispatch UI-independent | Medium | Predicted |
| 7 | Add editable project serialization and deterministic replay | Enables save/open/undo workflows | Round-trip fixture and malformed-input corpus | Version schema before adding fields | Medium | Predicted |
| 8 | Implement native renderer adapter for DAK desktop services | Needed to display a live designer | Renderer capability negotiation and host integration tests | Do not fake input, GPU or window services | Low | Predicted |
| 9 | Build RGUI Studio workspace (palette, canvas, tree, inspector) | Depends on renderer and event contract | Interactive editing, undo/redo and responsive preview | Deliver a small editor slice before full designer | Medium | Predicted |
| 10 | Add Reaper syntax/IR integration, code generation and packaged examples | Finalizes the source-to-native workflow | Parser, typed IR, source maps, generator and end-to-end sample | Keep proposed syntax marked unsupported until gates pass | Low | Predicted |

## Known / Inferred / Unknown

### Known
- Reaper uses C17 for required native implementation anchors.
- \`ui_extent\` already provides geometry, scaling, breakpoints and motion helpers.
- The repository has CMake/CTest integration and Reaper \`.rpr\` modules.
- RGUI core source and regression test files have been added to this feature branch.

### Inferred
- The existing UI extent primitives can remain a leaf dependency of the future layout/editor layers.
- The DAK desktop host is the intended first native presentation backend.

### Unknown
- Whether the current supported CI matrix has a live graphical DAK backend available.
- Which rendering/input API is currently stable enough for a production Studio surface.
- Whether all Reaper DSL constructs needed for declarative UI can be accepted without a grammar/IR extension.

## Reforecast trigger

After compilation, test results or a DAK backend inspection, update stages 3–10. Do not report the designer, renderer or DSL compiler as complete until their acceptance gates have executable evidence.
