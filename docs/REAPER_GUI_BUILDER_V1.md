# Reaper GUI Builder (RGUI) v1

**Status:** Native core foundation implemented; visual Studio and renderer integration are staged follow-up work.  
**Owner:** Reaper language engineering.  
**Native anchor:** C17 bounded component catalogue, design-tree validator and layout resolver.  
**Language surface:** `stdlib/gui_builder.rpr`.

## 1. Purpose

RGUI is the standard visual application construction subsystem for Reaper. It is intended to cover conventional desktop controls, application windows, desktop-shell surfaces, file-management views, settings pages, administration dashboards, developer panels, accessibility surfaces and productivity widgets.

The subsystem separates four responsibilities:

1. **Design description** — stable, serializable component tree and properties.
2. **Language policy** — Reaper contracts for component names, layout declarations and privileged actions.
3. **Native core** — immutable component and template catalogues, bounded document model, validation and deterministic layout.
4. **Platform integration** — rendering, input, system services and executable packaging through explicit backends.

The native core does not imply that a platform renderer or privileged system service is installed.

## 2. Implemented in this increment

- A typed component catalogue spanning core controls, layout containers, navigation, desktop shell, file manager, settings, monitoring, hardware, security, network, storage, developer, accessibility, media and productivity categories.
- Fourteen starter application templates.
- A bounded design document with a maximum of 128 nodes.
- Stable component IDs and parent references.
- Container-parent validation, duplicate-ID rejection, unknown-component rejection and cycle detection.
- Six direct-child layout algorithms: absolute, horizontal flex, vertical flex, grid, dock and flow.
- Minimum/maximum size constraints and overflow diagnostics.
- Component-level capability requirements and explicit confirmation for privileged components.
- A Reaper policy module for layout/source validation and capability dispatch.
- A JSON Schema for the serializable design document.
- A native C regression test target integrated into CMake/CTest.

## 3. Component catalogue

The catalogue is immutable and safe for concurrent reads. Each descriptor contains:

- stable enum kind and machine-readable name;
- category;
- container, interactive, system and privileged flags;
- required capability mask;
- default width and height.

The catalogue is metadata, not a claim that every component has a live platform renderer. Platform-specific presentation is supplied by a backend. Unknown component names fail closed.

## 4. Document model

A document has one root container and up to 127 descendants. Every node carries:

- non-zero stable ID and parent ID;
- component kind;
- child layout mode;
- visibility/enabled flags;
- preferred frame;
- minimum and maximum width/height;
- layout gap and optional grid column count;
- dock edge where the parent uses dock layout.

The C API uses fixed-size storage. It does not allocate memory while adding nodes or resolving a layout. Node insertion validates the candidate and rolls the document back if the resulting tree is invalid.

### Layout behavior

| Layout | Rule |
|---|---|
| Absolute | Child frame is relative to the supplied parent rectangle. |
| Horizontal | Fixed preferred widths are reserved; zero width shares remaining space. |
| Vertical | Fixed preferred heights are reserved; zero height shares remaining space. |
| Grid | Explicit columns are preferred; otherwise a square-ish grid is selected. |
| Dock | Children reserve left/right/top/bottom regions; one optional final fill child receives the remainder. |
| Flow | Column count is inferred from available width and minimum item width, then arranged row-major. |

The caller resolves each container independently, allowing a renderer or designer to walk the tree without coupling layout to a windowing API. Failed layouts do not update the caller's written-item count.

## 5. Capability model

A component requiring filesystem, network, process, device, security, power, display, audio, privacy or system-settings access declares that requirement in its descriptor.

`rgui_component_authorize` checks the granted bitmask and reports missing capabilities. Components marked privileged additionally require an explicit confirmation flag. This function is an admission check only; the platform service must still enforce the capability at the operation boundary.

The Reaper policy module mirrors the fail-closed decision shape for source-level workflows. File operations default to read-only behavior; mutating operations require an explicit filesystem grant and confirmation.

## 6. Starter templates

- Basic Window
- File Manager
- Settings Center
- Task Manager
- Device Manager
- Network Center
- Security Center
- Desktop Shell
- Notification Center
- Audio Application
- Media Player
- Terminal
- Login Manager
- Control Panel

The descriptors define the intended root component and required capabilities. They are not yet an automatic code generator.

## 7. Reaper source policy

Import `gui_builder.rpr` explicitly. The module exposes contracts for component names, layout properties, node dimensions, capability confirmation and build dispatch.

The native C API is currently the executable design-tree and layout implementation. A future `ui::window` declaration syntax must be added to the grammar, parser, typed AST/IR, diagnostics, formatter and conformance suite before being presented as compiler-supported syntax.

## 8. Build and verification

The build adds:

- CMake target: `reaper_gui_builder`;
- public header: `include/reaper/gui_builder.h`;
- implementation: `src/gui_builder.c`;
- test executable: `reaper-gui-builder-tests`;
- CTest test: `native-gui-builder-core`.

Run with the project's normal C17 test configuration:

```sh
cmake -S . -B build -DREAPER_BUILD_TESTS=ON
cmake --build build --target reaper-gui-builder-tests
ctest --test-dir build --output-on-failure -R native-gui-builder-core
python -m reaper --check stdlib/gui_builder.rpr
python -m reaper --check examples/gui_builder/file_manager_policy.rpr
```

## 9. Explicit non-claims and next integration gates

This increment does **not** yet provide the actual graphical RGUI Studio window, native drawing/input backend, live event dispatcher, drag-and-drop editing surface, theme renderer, data-binding runtime or executable application code generator. It establishes the typed core and contracts required to build them without coupling Reaper semantics to one GUI platform.

The next gates are:

1. compile and test this C17 core on the repository's supported hosts;
2. add a platform-neutral event/state contract and regression corpus;
3. implement a renderer adapter against the DAK desktop contracts;
4. build the visual Designer, Palette, Inspector and Component Tree;
5. implement editable project serialization and recovery;
6. integrate Reaper DSL syntax through typed AST/IR and diagnostics;
7. add code generation, packaging and sample applications;
8. validate accessibility, DPI and multi-monitor behavior on real targets.


## Legacy Flow UI import bridge

A compatibility importer translates the data-only Flow UI Builder files supplied with the legacy 15-screen pack into the existing `reaper.gui-builder.v1` project format. Reaper Studio exposes this through **Import Flow**; the CLI is `python -m reaper ui-import-flow`. The importer is bounded and rejects executable expressions and arbitrary imports. Callback names and properties not expressible in RGUI v1 remain inert project metadata. See [REAPER_LEGACY_FLOW_UI_IMPORT_V1.md](REAPER_LEGACY_FLOW_UI_IMPORT_V1.md) for the supported source subset, conversion rules and verification commands.
