# Reaper Loom v1

**Artifact:** `reaper.loom-artifact/v1`  
**Input:** `reaper.project/v1`, `reaper.project.v2` or `reaper.studio-project.v1` manifest  
**Output:** one self-contained HTML workspace atlas  
**Status:** implemented as a local, read-only project view

## Why Loom exists

A Reaper workspace is more than a folder of `.rpr` files. Entry points, transitive imports, type diagnostics, effect requirements and source identity are related parts of one program. Loom makes those relations visible in one portable artifact while reusing the existing project checker and module loader.

Loom does not introduce a second parser, a new source grammar, or a second permission model. The project checker remains authoritative for manifest validation, import confinement, static analysis and effect policy.

## Build an atlas

```sh
python -m reaper loom path/to/reaper.project.json
```

The default output is `reaper.loom.html` beside the manifest. Loom detects the manifest schema and supports the static project-check contract (`reaper.project/v1`), the Language Platform v2 workspace contract (`reaper.project.v2`) and Reaper Studio project manifests (`reaper.studio-project.v1`). No manifest migration is needed. Choose another HTML destination with `--output`:

```sh
python -m reaper loom path/to/reaper.project.json --output build/workspace.html
python -m reaper loom path/to/reaper.project.json --json
```

The generated page works offline. It contains project status, entry points, import closures, per-module source fingerprints, local effect summaries and any static-check issues. The module list can be filtered in the browser and each module expands to show its imports and details.

## Data and safety contract

For `reaper.project/v1`, the project-check report exposes its already-computed module records, including import paths, source hashes, byte sizes, local effects, diagnostics and analysis status. For Language Platform v2 and Studio projects, Loom uses the versioned workspace configuration and the same root-confined import scanner, then checks each discovered source through the v2 compiler/type/effect pipeline. Project-wide effects are reconciled against the workspace grants. The graph digest is deterministic for the analyzed source snapshot.

Loom is a presentation layer over that report. It does not execute `.rpr` code, invoke a compiler, install dependencies, access the network, or grant runtime capabilities. HTML output is written through a temporary sibling file and an atomic replace. The output must use an `.html` or `.htm` extension and cannot overwrite the manifest or an indexed project source file. User-controlled labels and diagnostics are HTML-escaped; the page has no external assets or network requests.

A `REVIEW` atlas is still generated when static checking finds project errors, so the developer can inspect the partial graph and attention points. The CLI exits non-zero when static checking fails.

## Verification

```sh
python -m unittest tests.test_loom tests.test_project_cli -v
python -m compileall -q reaper/loom.py reaper/project_cli.py tests/test_loom.py
```

## Deliberate limits

Loom is a source-workspace atlas, not a build orchestrator, debugger, package registry, or replacement for Reaper Studio. It displays the static import graph and analysis results available from the current checker; it does not claim compiler or runtime readiness based on a successful static project check.
