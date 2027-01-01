# Reaper Project Atlas v1

**Contract:** `reaper.project-atlas.v1`  
**CLI:** `reaper project atlas`  
**Host surface:** Reaper Studio command, toolbar and File menu  
**Output:** self-contained local HTML  
**Status:** implemented static project-map slice; build, test and runtime orchestration are not claimed

## 1. Purpose

Project Atlas turns a multi-file Reaper source project into one inspectable artifact. It presents the entrypoints, transitive `.rpr` imports, dependency edges, per-module source hashes, static-check status and inferred effect closure in a single offline report.

Atlas is a projection over the existing Reaper project checker and module loader. It does not introduce a second parser, a second type checker, new language syntax, a package resolver or a parallel project graph.

## 2. Inputs and compatibility

The command accepts a repository atlas manifest, a project manifest/directory or one source file:

1. A repository root containing `project-atlas/atlas.json` (architecture view).
2. The `project-atlas/atlas.json` manifest itself.
3. A directory containing `reaper.project.json`.
4. A `reaper.project/v1` project manifest or a Studio-managed `reaper.studio-project.v1` manifest.
5. One Reaper source file, including `.rpr`.

The existing manifest contracts are deliberately adapted at the Atlas boundary:

| Existing schema | Source of truth | Atlas treatment |
|---|---|---|
| `project-atlas.v1` | Repository architecture registry | Validated and rendered as the repository-level compiler spine, system-module catalog, source registry, verification recipes and ecosystem map; it does not claim a source build or static project pass. |
| `reaper.project/v1` | Project checker | Validated unchanged by `check_project` |
| `reaper.studio-project.v1` | Studio project backend | Strictly validated, then mapped in memory to one checker entrypoint |
| Single `.rpr` source | Source file | Mapped in memory to a single-entrypoint project |

The source manifest is never rewritten by Atlas. Studio project identifiers and revisions remain visible in the report.

## 3. Commands

~~~sh
# Build the repository-level map from the Reaper repository root
reaper project atlas .

# Or point directly at the checked-in architecture manifest
reaper project atlas project-atlas/atlas.json

# Build the default report in .reaper/reports/project-atlas.html
reaper project atlas path/to/project

# Select a project manifest explicitly
reaper project atlas path/to/project/reaper.project.json

# Map one source file and its transitive imports
reaper project atlas path/to/src/main.rpr

# Choose an output path
reaper project atlas path/to/project --output ./artifacts/project-atlas.html

# Emit the report data as JSON as well as the HTML artifact
reaper project atlas path/to/project --json
~~~

The same operation is available from Reaper Studio through **File → Project Atlas…**, the **Atlas** toolbar command, or the command palette.

When the active editor buffer has unsaved changes, Studio asks the existing save path to complete first. Atlas therefore does not quietly inspect an older on-disk copy while the visible source has changed.

## 4. Report model

The project-level report extends `reaper.project-check-report/v1` with a normalized graph projection. When `project-atlas/atlas.json` is found, the report also carries an `architecture` section containing the repository identity, compiler flow, system-module catalog, canonical documentation sources, verification recipes, ownership boundaries and ecosystem links. The repository-only view is marked `INDEXED`, not `PASS`; it does not run a source-level project check.

The project-level report adds these graph fields:

- `modules[]`: relative path, module kind, SHA-256, source byte length, local effects, imports and static analysis status.
- `edges[]`: resolved `from` / `to` module relationships.
- `project_module_count`: count of modules under the project root.
- `project_id`, `revision`, `manifest_schema`: project identity when supplied by Studio.
- `graph_sha256`: deterministic digest of the checked entrypoint/module graph.

Module kinds distinguish project sources from the packaged Reaper standard library. File paths in the report are project-relative rather than machine-specific absolute paths, except for the manifest location retained as report provenance.

## 5. Visual artifact

The HTML report contains (when a repository manifest is present, both architectural and project-level views are shown):

- Project identity, revision and manifest contract.
- Repository compiler spine: Source → Frontend → Meaning → FlowIR → Verify → Lower.
- Declared system modules and clickable links to the canonical architecture/reference files.
- Verification recipes, ownership boundaries and ecosystem connections.
- Summary counts for modules, import edges, entrypoints and source bytes.
- Selectable dependency graph.
- Searchable module inventory.
- Module inspector with source hash, imported modules and local effect data.
- Entrypoint status and transitive effect closure.
- Static diagnostics and a visible verification boundary.

The HTML file is self-contained: its CSS, graph renderer, report data and interaction code are embedded. It does not fetch fonts, scripts, graph libraries, analytics or remote assets.

## 6. Evidence and maturity rules

For a project manifest or `.rpr` source, Atlas runs the existing non-executing `check_project` analysis. It parses each entrypoint and transitive import, performs the existing static module checks, observes path and source-size limits, and reports the inferred effect closure.

For a repository-only `project-atlas.v1` input, Atlas validates the manifest schema and that every referenced source document stays inside the repository and exists. It renders the declared architecture as an index; it does not run a compiler graph, infer implementation dependencies or claim that the documented modules are independently verified. When an `.rpr` file is selected inside a repository carrying this manifest, Atlas combines the declared architecture layer with the real static import graph for that source project.

Atlas does **not**:

- Execute a Reaper program.
- Invoke a native compiler or produce an executable.
- Run unit, integration or conformance tests.
- Start a debugger or claim a runtime session.
- Download or install package dependencies.
- Grant host capabilities or act as an operating-system sandbox.

The page marks build/compile and tests/runtime as **Not assessed**. A passing static project check is not a compiler, test-suite or release-readiness pass.

## 7. Safety and output rules

- Project entrypoints and imports remain confined by the existing project checker to the project root and packaged Reaper standard library.
- The existing import-depth, module-count, per-source and total-source budgets remain in force.
- Studio manifests are validated with an exact schema and safe relative entrypoint before adaptation.
- Repository Atlas manifests are versioned, reject duplicate IDs/keys and validate all linked documentation paths inside the repository.
- Duplicate JSON object keys are rejected at the Atlas boundary.
- HTML text is escaped and embedded JSON escapes HTML-significant characters; interactive rendering uses text nodes rather than interpreting source text as markup.
- Output is written through a same-directory temporary file and atomic replacement.
- The output cannot overwrite a project manifest or a discovered project source module.
- A symbolic-link destination is rejected.

Atlas is a local report generator. It does not claim cross-process locking or an operating-system security sandbox.

## 8. Verification

Focused tests:

~~~sh
python -m unittest tests.test_project_cli tests.test_project_atlas -v
python -m compileall -q reaper/project_cli.py reaper/project_atlas.py reaper/desktop.py tests/test_project_atlas.py
~~~

The new test module covers repository Atlas validation and rendering, inherited repository architecture for `.rpr` inputs, Studio manifest adaptation, single-source input, directory discovery, graph edges, offline HTML generation, hostile-name escaping, duplicate keys, unsafe paths and protected output targets.
