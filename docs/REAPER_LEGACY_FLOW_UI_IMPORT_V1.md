# Reaper Legacy Flow UI Import v1

**Owner:** Reaper GUI Builder  
**Destination:** `reaper.gui-builder.v1`  
**Implementation:** `reaper/gui_builder_flow_import.py`  
**Studio entry:** RGUI Studio → **Import Flow**  
**CLI entry:** `python -m reaper ui-import-flow`

## Purpose

The supplied standalone UI Builder archives use a retired, data-only `flow ... -> Window` dialect. Reaper already owns the canonical language frontend, RGUI project schema, C17 component catalogue, deterministic layout resolver, Studio editor and native generator. This importer is a compatibility bridge into those existing services; it does not add a competing compiler grammar, scene runtime, renderer or project format.

## Import

Import one source file:

```sh
python -m reaper ui-import-flow path/to/builder.ui.rpr
```

Validate a folder without writing output:

```sh
python -m reaper ui-import-flow path/to/extracted-pack --check
```

Convert every `.rpr` under a folder:

```sh
python -m reaper ui-import-flow path/to/extracted-pack --output build/rgui-imports
```

The importer writes a sibling `.rgui.json` file, or preserves relative paths below the selected output directory. Open each resulting project in Reaper RGUI Studio, continue editing the native design tree, then use the existing C17 export/build commands. Original source files are not modified.

## Accepted source and safety boundary

The importer accepts only:

- `import ui_schema` and `import theme_tokens`;
- one `flow <name> -> Window { ... }` root;
- at most one optional, scalar-only designer-state flow;
- literal strings, booleans and finite numeric values;
- `Panel`, `Button`, `Label`, `Slider` and `Grid` nodes with explicit property allowlists;
- bounded source, token, depth, state and node counts.

It rejects executable expressions, function calls, arbitrary imports, duplicate keys/IDs, unsupported components, invalid colors, malformed strings, invalid geometry and invalid slider ranges. Imported callback names are metadata only: no callback is run, bound to a native action, or treated as a shell command.

## Compatibility notes

Legacy sources can contain per-node fill colors, stroke/radius hints, slider ranges and designer state. The current RGUI v1 schema has one semantic document theme and its own typed node/layout model; it does not expose arbitrary per-node fill styling or the retired state model. The importer maps the semantic theme, maps `Grid` to a panel using the native grid layout, and records legacy-only hints and ID mappings in project metadata. Where available, the nearest `theme.tokens.json` is discovered automatically, including the pack layout where tokens live above `src/`. The conversion does not claim pixel-identical rendering of the old HTML stand files.

## Verification

```sh
python -m unittest tests.test_gui_builder_flow_import -v
python -m unittest tests.test_gui_builder_project tests.test_gui_builder_rpr -v
```
