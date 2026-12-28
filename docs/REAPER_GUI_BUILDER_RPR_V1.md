# Reaper interface shells and RGUI import v1

**Owner:** Reaper  
**Source:** `examples/gui-builder/ivan_vhs_shells.rpr`  
**Output:** `reaper.gui-builder.v1` projects  
**Scope:** interface composition, project metadata and presentation contracts for the ten Ivan-VHS repositories

## What is included

The original ten-project concept collage is represented as one canonical Reaper source file. Its immutable declarations carry the shared repository catalog plus two ready-to-open RGUI documents:

- `collage` — 1440 × 900 repository overview with a three-column Bento composition, category summary, ecosystem layers and footer.
- `inspector` — 1440 × 900 repository explorer and a fixed Pytyliki detail view showing architecture, stack and implementation boundaries.
- `repository_catalog` — all ten source entries, including descriptions, technology stacks, architecture notes and maturity boundaries.

The project palette is local to this example (black, white, yellow and neutral gray). The global MORA token set is not overwritten. Product responsibilities remain separate: Reaper owns the source language and UI project format; each repository continues to own its domain behavior.

## Import

From the Reaper repository root:

```sh
python -m reaper.gui_builder_rpr examples/gui-builder/ivan_vhs_shells.rpr --name collage
python -m reaper.gui_builder_rpr examples/gui-builder/ivan_vhs_shells.rpr --name inspector
```

An explicit destination can be supplied:

```sh
python -m reaper.gui_builder_rpr examples/gui-builder/ivan_vhs_shells.rpr --name collage --output build/ivan-vhs-shells-collage.rgui.json
```

Open the resulting `.rgui.json` file in Reaper GUI Builder Studio. The two checked-in `.rgui.json` examples are ready-to-open snapshots generated from the same source payload.

## Additional Stand v4 preset set

The Studio preset library at `reaper/gui_builder_presets.rpr` adds three immutable declarations: `studio`, `deck` and `fighters`. They use the same seven-item source envelope and 20-field node rows described below. Open the visual workflow and round-trip export details in [REAPER_GUI_BUILDER_V2_RU.md](REAPER_GUI_BUILDER_V2_RU.md).

The GUI Builder can also serialize an already-validated RGUI project back to this literal-only source form. Export uses an atomic file replacement and does not execute Reaper expressions.

## Source format and safety

The importer uses the canonical Reaper parser. It accepts only top-level immutable `make` declarations containing scalar literals and nested lists. It rejects mutable declarations, calls, unresolved names, imports, functions, executable expressions, duplicate identifiers, excessive source size, excessive literal depth and invalid RGUI documents. It does not evaluate the source or grant host capabilities.

The versioned source envelope is a seven-item positional list:

1. `reaper.gui-builder.source.v1`
2. document identifier
3. root node identifier
4. viewport width and height
5. node rows
6. document metadata
7. seven semantic theme colors

Each node row contains 20 fields in this order: id, parent id, component, child layout, x, y, width, height, minimum width, minimum height, maximum width, maximum height, gap, grid columns, dock edge, visible, enabled, text, allowlisted click action and action message.

## Native host boundary

These examples are intentionally static interface compositions. They preserve the source's product catalog, visual hierarchy, grid, category labels, explorer/detail split and architecture notes, but the current RGUI v1 Win32 host does not yet provide the source prototype's dynamic search, category filtering, live repository selection, modal tab state, clipboard actions, progress simulation or per-product executable workflows.

The RGUI host currently renders the validated component tree, converts UTF-8 node captions to UTF-16 before Win32 drawing, and supports its existing allowlisted action contract. The visible search and category regions in this specimen are presentation placeholders, not live controls. Do not advertise them as interactive until an explicit state/event model, keyboard/accessibility behavior and host parity tests have been added.

The next native vertical slice should add typed state bindings and a small, allowlisted event set (search text, category selection, selected repository, tab selection and dialog open/close), then connect the inspector and collage to that shared state model. Domain operations remain behind each product's own API and are not moved into Reaper.

## Verification

Focused tests:

```sh
python -m unittest tests.test_gui_builder_rpr tests.test_gui_builder_project -v
```

Full repository verification:

```sh
make verify-all
```
