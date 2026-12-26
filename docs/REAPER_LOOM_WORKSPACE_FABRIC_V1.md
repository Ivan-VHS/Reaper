# Reaper Loom — Workspace Fabric v1

Reaper Loom is a read-only integration surface for the Reaper language repository. It turns the existing language, toolchain, execution, native implementation, developer experience and verification evidence into one navigable workspace view.

## Authorities

Loom composes the repository's existing sources of truth; it does not create a second compiler or project format.

| Concern | Existing Reaper authority |
|---|---|
| Lexing and parsing | `reaper.lexer`, `reaper.parser` |
| Import graph, exports, cycle checks and inferred effects | `reaper.modules.ModuleLoader.scan_contracts` |
| Multi-entrypoint project checks | `reaper.project_cli.check_project` |
| File formats and suffix classification | `reaper.file_formats.file_format` |
| Local toolchain lookup | `reaper.toolchain_inventory.discover_toolchain` |
| Architecture ownership | `docs/ARCHITECTURE.md` |

The system map is a projection of documented boundaries. An edge does not imply backend feature parity.

## Commands

```sh
python -m reaper loom scan . --output reaper.loom.report.json
python -m reaper loom doctor . --output reaper.loom.doctor.json
python -m reaper loom graph examples/flow.rpr --output flow.loom.graph.json
```

Open `web-surfaces/reaper-loom/index.html` in a browser and import the JSON reports. The panel is static and does not need a web server.

## File semantics

- `.rpr` is the canonical Reaper language source extension.
- `.ka` selects the Ukrainian Reaper source profile.
- Loom calls the existing file-format registry rather than introducing suffix aliases.
- Loom does not treat `.rpr` files as DAW sessions.

## Report types

- `reaper.loom.workspace.v1`: read-only file metadata, suffix/family totals, layer evidence, declared edges, optional root project-check result, toolchain path inventory and deterministic fingerprints.
- `reaper.loom.module-graph.v1`: non-executing module closure, import edges, exports, inferred local effects, diagnostics and graph digest.
- `reaper.loom.doctor.v1`: anchor, source-example, suffix-registry and optional project-manifest checks.

The workspace report is described by `schemas/reaper-loom-workspace.v1.schema.json`.

## Boundaries

Loom does not execute programs or imports; rewrite source or manifests; run compilers, formatters or debuggers; claim C17/VM/backend parity; run the full CI suite; or infer a successful build from file presence. `doctor` parses and statically checks two canonical examples through the existing frontend and type checker.

Workspace and graph reports are evidence summaries, not security sandboxes. The module-graph adapter limits imports to the selected workspace and installed Reaper standard library.
