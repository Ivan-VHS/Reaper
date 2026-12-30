# Reaper Loom v1

**Purpose:** one visible, local artifact that connects Reaper source files, their checked import graph, effect requirements, diagnostics and source identities.

Reaper Loom is a read-only project surface over the existing project checker. It does not introduce a second parser, type checker, semantic graph or compiler. It never executes imported source, invokes a native compiler, downloads packages or grants host capabilities.

## Run

Inspect one .rpr entrypoint:

~~~sh
python -m reaper loom path/to/main.rpr
~~~

Inspect a multi-entrypoint project manifest:

~~~sh
python -m reaper loom path/to/reaper.project.json
~~~

Choose an explicit output path:

~~~sh
python -m reaper loom path/to/reaper.project.json --output build/project.loom.html
~~~

The installed console command is also available:

~~~sh
reaper-loom path/to/main.rpr --output build/main.loom.html
~~~

By default the dashboard is written atomically to:

~~~text
<project-root>/build/<project-name>.loom.html
~~~

The output is a self-contained HTML file. Its dependency graph is rendered as inline SVG; styles and the small module-search interaction are local to the document. No CDN, browser service or project server is required.

## What the artifact joins

- **Source topology:** manifest entrypoints, transitive imports and project-relative module names.
- **Module integrity:** source byte size and SHA-256 identity supplied by the existing static project checker.
- **Semantic status:** existing parse/type-check status and project diagnostics.
- **Effect policy:** aggregate effect requirements, with denied effects visibly distinguished.
- **Project identity:** the deterministic project-check graph digest.

A missing or rejected graph is shown as a project requiring attention; Loom does not hide validation failures to make the dashboard look complete.

## Contract boundary

The canonical manifest remains reaper.project/v1, defined by schemas/reaper-project.v1.schema.json. The checker remains the authority for path confinement, import limits, type checks and effect admission. Loom requests an optional module-detail projection from that checker for visualization; the ordinary checker report remains unchanged when include_modules is not requested.

Source-file mode creates a temporary manifest beside the selected source file, performs the same bounded project check, then removes the temporary file. Imported modules are restricted by the existing checker to the source directory and packaged Reaper standard library.

The result is an inspection snapshot, not a build artifact, package lock, executable bundle or claim of native backend readiness.

## Verification

~~~sh
python -m unittest tests.test_loom tests.test_project_cli -v
python -m compileall -q reaper/loom.py reaper/project_cli.py tests/test_loom.py
~~~
