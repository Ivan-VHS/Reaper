# Reaper Project Atlas v1

**CLI:** \`reaper project atlas\`  
**Input contract:** \`reaper.project/v1\`  
**Output contract:** \`reaper.project-atlas/v1\`  
**Status:** read-only project visualization over the existing static project checker

## Purpose

Project Atlas turns the existing multi-file project check into one visible,
shareable, local artifact. It does not add another source format, package
manager, parser, type checker, compiler or runtime.

It consumes the canonical \`reaper.project/v1\` manifest and the report returned
by \`reaper project check\`. The checker remains authoritative for source
resolution, import confinement, parsing, static type analysis, effect closure,
source hashes and graph identity. Atlas only adds a presentation/reporting
layer.

## Use

~~~sh
# Check remains available as before
python -m reaper project check path/to/reaper.project.json

# Generate a self-contained HTML dashboard and a JSON report
python -m reaper project atlas path/to/reaper.project.json

# Choose the output directory
python -m reaper project atlas path/to/reaper.project.json --out build/atlas

# Explicitly open the generated local dashboard
python -m reaper project atlas path/to/reaper.project.json --out build/atlas --open
~~~

Output:

~~~text
build/reaper-atlas/
  index.html
  project-atlas.json
~~~

The HTML is self-contained: it uses local CSS and inline SVG only, with no
external fonts, scripts, image hosts, telemetry or network calls. The JSON
contains the same project status, entrypoints, module records, import edges,
effect summary, diagnostics and graph digest used by the dashboard.

## Dashboard sections

1. **Module topology** — entrypoint nodes, resolved modules and directed import
   edges. A yellow border marks entrypoints; a failed module is outlined in red.
2. **Pipeline integrity** — manifest, import graph, syntax/static analysis and
   effect policy statuses.
3. **Module registry** — source SHA-256, size, direct imports and local effects.
4. **Effects & policy** — transitive effect closure compared with
   \`policy.deny_effects\`.
5. **Findings** — validation errors and static analysis failures.
6. **Provenance** — deterministic \`graph_sha256\`.

Native backend, conformance tests and runtime execution are labelled \`NOT RUN\`.
Project check does not invoke these systems, and Atlas must not present their
status as passed. A future Studio build/test/debug service can add its own
versioned evidence envelope; Atlas must consume that evidence rather than
manufacturing success from the presence of a source file or a UI panel.

## Graph report extension

\`reaper.project-check-report/v1\` now includes additive \`modules\` and \`edges\`
fields. Module paths are normalized relative paths. Standard-library paths
are prefixed with \`reaper-stdlib/\`. Each edge is
\`{ "from": module, "to": imported_module }\`. The graph digest covers the
normalized module records and edge list, so the same import graph yields the
same identity independent of filesystem root.

## Boundaries

- Atlas is read-only and never evaluates \`.rpr\` source.
- It does not alter \`reaper.project.json\`, package manifests, lockfiles or
  source files.
- It does not assert that package resolution, native compilation, tests,
  linking or execution succeeded.
- It does not create a second project manifest or replace package manager v1.
- HTML content is escaped; output has no external network dependency.

## Verification

~~~sh
python -m unittest tests.test_project_cli tests.test_project_atlas -v
python -m compileall -q reaper/project_cli.py reaper/project_atlas.py tests/test_project_atlas.py
~~~
