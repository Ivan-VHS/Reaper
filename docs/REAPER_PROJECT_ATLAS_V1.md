# Reaper Project Atlas v1

**Command:** `python -m reaper project atlas`  
**Input contract:** `reaper.project/v1`  
**Evidence source:** `reaper.project-check-report/v1`  
**Output:** one self-contained, offline HTML atlas; an optional JSON sidecar  
**Status:** implemented read-only project visualization

## Purpose

Reaper already has a source-level editor and a static multi-module project checker. Project Atlas joins those layers into one visible artifact without adding a second parser, an invented project DSL, or a separate compiler implementation.

The atlas is built from the same `check_project()` result that powers `reaper project check`. It presents the entrypoint set, the actual transitive `.rpr` import graph, source hashes, module sizes, exports, inferred local effects, diagnostics, and the project-level effect closure.

## Usage

~~~sh
python -m reaper project check path/to/reaper.project.json
python -m reaper project atlas path/to/reaper.project.json
python -m reaper project atlas path/to/reaper.project.json --output build/project-atlas.html
python -m reaper project atlas path/to/reaper.project.json --output build/project-atlas.html --json-output build/project-atlas.json
~~~

The default output is `reaper-project-atlas.html` beside the manifest. The HTML is a self-contained file: no development server, CDN, JavaScript package, remote font, or network connection is required. The optional JSON sidecar carries the same report for CI, tooling, or later integrations.

The command writes the visual artifact even when static analysis finds compiler or policy errors, so the failing nodes and findings remain inspectable. It exits non-zero when the project does not pass. A malformed or unsafe manifest is rejected before an artifact is written.

## Graph semantics

- A node represents a module actually discovered by the existing bounded project import scan.
- A directed edge represents a source import recorded by the canonical module loader.
- Entrypoint nodes are marked separately. Imported Reaper standard-library modules are displayed under the stable `reaper-stdlib/` prefix.
- Node state comes from the existing parser/type-checker result. An unavailable or incomplete graph is not presented as a verified graph.
- The graph digest is carried through from the project checker; source hashes remain available per module.

The inventory supports path filtering and status filtering. Selecting a node shows its imports, exports, local effects, diagnostics, size and SHA-256. The header summarizes module count, entrypoints, import links, source footprint and the union of inferred effects.

## Trust and compatibility boundaries

Project Atlas is read-only. Opening or generating an atlas does not execute Reaper source, invoke a native compiler, grant runtime capabilities, install packages, access devices, or change project files. It does not infer control-flow edges from arbitrary source text; the graph is strictly the import graph returned by the canonical loader.

The HTML escapes the project title and embeds report data with script-safe JSON encoding. Output files are written through a temporary file followed by an atomic replace. The manifest and every project source module are protected from both HTML and JSON output paths; output suffixes are checked, and symlinked output targets are rejected.

No grammar, Semantic Core, Typed AST, FlowIR, runtime, or `.rpr` syntax changes are introduced by this feature.

## Verification

~~~sh
python -m unittest tests.test_project_cli tests.test_project_atlas -v
python -m compileall -q reaper/project_cli.py reaper/project_atlas.py tests/test_project_atlas.py
~~~
