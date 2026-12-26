# Reaper Project Atlas v1

**Contract:** \`reaper.project-atlas.v1\`  
**CLI:** \`reaper project atlas\`  
**Host surface:** Reaper Studio command, toolbar and File menu  
**Output:** self-contained local HTML  
**Status:** implemented static project-map slice; build, test and runtime orchestration are not claimed

## 1. Purpose

Project Atlas turns a multi-file Reaper source project into one inspectable artifact. It presents the entrypoints, transitive \`.rpr\` imports, dependency edges, per-module source hashes, static-check status and inferred effect closure in a single offline report.

Atlas is a projection over the existing Reaper project checker and module loader. It does not introduce a second parser, a second type checker, new language syntax, a package resolver or a parallel project graph.

## 2. Inputs and compatibility

The command accepts four forms:

1. A directory containing \`reaper.project.json\`.
2. A \`reaper.project/v1\` project manifest.
3. A Studio-managed \`reaper.studio-project.v1\` manifest.
4. One Reaper source file, including \`.rpr\`.

The two existing project manifests are deliberately adapted at the Atlas boundary:

| Existing schema | Source of truth | Atlas treatment |
|---|---|---|
| \`reaper.project/v1\` | Project checker | Validated unchanged by \`check_project\` |
| \`reaper.studio-project.v1\` | Studio project backend | Strictly validated, then mapped in memory to one checker entrypoint |
| Single \`.rpr\` source | Source file | Mapped in memory to a single-entrypoint project |

The source manifest is never rewritten by Atlas. Studio project identifiers and revisions remain visible in the report.

## 3. Commands

~~~sh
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

The static report extends \`reaper.project-check-report/v1\` with a normalized graph projection:

- \`modules[]\`: relative path, module kind, SHA-256, source byte length, local effects, imports and static analysis status.
- \`edges[]\`: resolved \`from\` / \`to\` module relationships.
- \`project_module_count\`: count of modules under the project root.
- \`project_id\`, \`revision\`, \`manifest_schema\`: project identity when supplied by Studio.
- \`graph_sha256\`: deterministic digest of the checked entrypoint/module graph.

Module kinds distinguish project sources from the packaged Reaper standard library. File paths in the report are project-relative rather than machine-specific absolute paths, except for the manifest location retained as report provenance.

## 5. Visual artifact

The HTML report contains:

- Project identity, revision and manifest contract.
- Summary counts for modules, import edges, entrypoints and source bytes.
- Selectable dependency graph.
- Searchable module inventory.
- Module inspector with source hash, imported modules and local effect data.
- Entrypoint status and transitive effect closure.
- Static diagnostics and a visible verification boundary.

The HTML file is self-contained: its CSS, graph renderer, report data and interaction code are embedded. It does not fetch fonts, scripts, graph libraries, analytics or remote assets.

## 6. Evidence and maturity rules

Atlas runs the existing non-executing \`check_project\` analysis. It parses each entrypoint and transitive import, performs the existing static module checks, observes path and source-size limits, and reports the inferred effect closure.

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

The new test module covers legacy Studio manifest adaptation, single-source input, directory discovery, graph edges, offline HTML generation, hostile-name escaping, duplicate keys, unsafe entrypoints and protected output paths.
