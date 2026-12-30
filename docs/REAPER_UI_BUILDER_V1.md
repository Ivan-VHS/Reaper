# Reaper Studio UI Builder v1

**Schema:** `reaper.studio-ui.v1`  
**Source of truth:** one top-level `make ui := { ... }` declaration in an ordinary `.rpr` file  
**Model and host:** `reaper/ui_builder.py`, `ReaperUIBuilder` in Reaper Studio  
**Verification:** `tests/test_ui_builder.py`  
**Maturity:** AST-backed design model, validated source round-trip and desktop builder surface; not a general application runtime or production UI renderer.

> **Scope note:** this document covers the AST-backed component design model in `reaper/ui_builder.py`. The Reaper-native project/canvas product is the separate **UI/UX Builder** in `reaper/ui_ux_builder.py`; its 8 px mouse move/resize workflow is documented in [UI_UX_BUILDER_V1_RU.md](UI_UX_BUILDER_V1_RU.md). The two schemas are intentionally not interchangeable.

## Purpose

The UI Builder is a visual editing surface for Reaper-native UI descriptions. It does not export React, HTML or a second proprietary project format. The design is stored as ordinary Reaper map/list/scalar values inside the current source file. The existing Reaper parser reads the declaration; the existing editor buffer receives validated builder changes. This keeps source control, review and compilation workflows attached to one canonical artifact.

The builder is intentionally a layer in Reaper Studio, not a replacement for the language frontend, runtime or compiler. UI properties are data in the current v1 schema. A property descriptor does not implicitly create an event handler, network request, persistence operation or executable effect.

## Source shape

A design is a top-level declaration with the following envelope:

- `schema`: exact schema identifier `reaper.studio-ui.v1`.
- `version`: integer schema version (currently `1`).
- `name`: human-readable screen name.
- `root`: a container component.

Every component descriptor has exactly four fields: `type`, `id`, `props` and `children`. IDs are unique within the design and are stable editing anchors. Component property keys are type-specific; unknown keys are rejected rather than silently ignored.

Example:

~~~rpr
make ui := {
    schema: "reaper.studio-ui.v1",
    version: 1,
    name: "Audio Profile",
    root: {
        type: "column",
        id: "root",
        props: { gap: 12, padding: 16, tone: "surface" },
        children: [
            {
                type: "text",
                id: "heading",
                props: { text: "Audio profile", size: "title" },
                children: []
            },
            {
                type: "button",
                id: "save",
                props: { text: "Save profile", variant: "primary" },
                children: []
            }
        ]
    }
}
~~~

The supported v1 component set is `column`, `row`, `card`, `text`, `button`, `input`, `checkbox`, `slider` and `spacer`. Root nodes must be containers. Leaves cannot contain children. Validation is bounded to 256 nodes and 24 levels of depth. IDs, property names, numeric ranges, finite slider values, text lengths and enum values are validated before a design is accepted.

## Current Studio workflow

1. Open or create a Reaper `.rpr` source file.
2. Open **UI/UX Builder** from the menu or toolbar, or press `Ctrl+Shift+B`.
3. Select a component in the layer tree or on the preview canvas.
4. Add a child component, move it among siblings, delete it (the root is protected), or edit its supported properties.
5. Builder edits replace only the AST-ranged top-level `make ui` declaration in the editor buffer; other Reaper source is preserved.
6. Use **Synchronize from editor** to re-read a manually edited design declaration.
7. Save the source file from the main IDE with `Ctrl+S`.

The preview offers nominal desktop (1280 px), tablet (768 px) and mobile (375 px) widths. It is a design-time canvas approximation, not the target platform's native layout engine. The dark obsidian, white and yellow palette is the Builder's current visual identity; it does not force the same palette onto the application being designed.

## Ownership and safety

- The Reaper parser owns source syntax and source positions.
- The design model owns v1 component/property validation and serialization.
- The Tk host owns the window, canvas drawing, selection and editor-buffer updates.
- The compiler and runtime remain independent of Tkinter and the design-time canvas.
- Reading a project does not run it. The Builder only parses the current Reaper source.
- No arbitrary code is evaluated by the preview. Controls are visual design elements; they do not yet execute application actions.
- Invalid source, duplicate design declarations, unsupported values and invalid component trees are rejected.
- Source changes are made in the editor buffer and remain unsaved until the user saves the file.

## Built-in template gallery

Reaper Studio now provides a built-in gallery of fifteen canonical Reaper UI workbench layouts. Open UI/UX Builder with Ctrl+Shift+B, then choose “Открыть галерею шаблонов”. Applying a template updates only the AST-ranged make ui declaration in the editor buffer; surrounding source remains intact and still requires Ctrl+S to save.

The archive loader validates the manifest and every design before listing the template. These are design-time layouts, not connected application backends. See docs/REAPER_UI_WORKBENCH_GALLERY_V1.md for the archive contract, safety limits and verification commands.

## Deliberate gaps

This version does **not** claim the complete five-pillar manifesto:

| Area | Current state |
|---|---|
| Reaper-native source envelope and AST-ranged update | Implemented in v1 |
| Layer tree, selection, add/remove/reorder | Implemented in v1 |
| Property inspector for supported v1 properties | Implemented baseline; additional typed editors remain |
| Canvas preview and nominal viewport widths | Implemented approximation |
| Automatic code-to-canvas synchronization | Explicit re-read action; live editor observation is not yet implemented |
| Production flex/grid/constraint layout engine | Not implemented |
| Runtime widget execution or event/action binding | Not implemented |
| ReaperUXFlow route/state graph editor | Not implemented |
| ReaperDataUI schema binding, network and offline queue simulation | Not implemented |
| ReaperQualityForge contrast, touch-target and localization analysis | Not implemented |
| Native Windows renderer, GPU compositor and accessibility audit | Not implemented |
| Drag/drop, multi-screen navigation and reusable component library | Not implemented |

The current implementation is an editable, validated visual projection of a literal design model. Do not describe it as a fully functioning visual application generator until the missing runtime, layout and quality services have their own executable contracts and conformance evidence.

## Acceptance and verification

The Builder's unit tests cover:

- round-tripping the default design and nested Unicode designs through Reaper source;
- executing the serialized declaration through the Reaper reference runtime;
- preserving unrelated source when appending or replacing the design declaration;
- rejecting duplicate declarations, component IDs, unsupported tree shapes and invalid property ranges;
- converting parser failures into explicit Builder errors.

The parser regression suite must also pass for list and map literals in both supported reference execution paths. Use the repository-level verification entry point after merging:

~~~sh
python -m unittest tests.test_ui_builder tests.test_language_maps tests.test_source_spans -v
make verify-all
~~~

A passing model test does not prove that the Windows window was launched or visually qualified. Desktop packaging and a screenshot from the actual application remain separate release gates.
