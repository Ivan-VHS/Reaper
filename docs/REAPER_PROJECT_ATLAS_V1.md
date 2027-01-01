# Reaper Project Atlas v1

**Command:** \`python -m reaper project atlas\`  
**Input contract:** \`reaper.project/v1\`  
**Analysis report:** \`reaper.project-check-report/v1\`  
**Output:** one self-contained HTML file

## Purpose

Project Atlas gives a multi-file Reaper project one visible, portable surface. It is deliberately built on the existing project manifest and static checker instead of creating a second project format, parser, editor or dependency scanner.

~~~sh
python -m reaper project atlas path/to/reaper.project.json
python -m reaper project atlas path/to/reaper.project.json --output build/project-atlas.html
~~~

The default output is \`reaper-project-atlas.html\` beside the manifest. The command returns exit code 0 only when static project validation passes. A failing project still receives an Atlas with its diagnostics, and the command returns exit code 1.

## What the Atlas connects

- Entry points from the existing project manifest.
- The transitive import graph already discovered by \`ModuleLoader.scan_contracts\`.
- Per-module exports, diagnostics, local effects and source SHA-256 fingerprints.
- Project-wide effect closure, denied effects and the deterministic graph digest.
- A searchable, filterable module inventory and clickable dependency map.

The dependency arrows point from importer to imported module. The graph is capped at 96 visible nodes for readability; the full module inventory remains present in the report.

## Boundaries

Atlas is a read-only inspection artifact. It does not execute \`.rpr\` source, invoke the interpreter or native backend, run tests, write project sources, access devices, or make network requests. The UI labels execution and native build as not run rather than simulating successful stages.

The HTML is self-contained: styling and filtering logic are embedded, with no CDN, remote font, telemetry, server or external JavaScript dependency. User-controlled labels and diagnostic text are HTML-escaped. Filtering uses DOM text/data attributes and does not inject markup.

Atlas is a report surface, not a replacement for Reaper Studio Native Workbench. The editor, AST/Inspector and source-editing workflow remain owned by the existing Studio implementation; Atlas adds the missing whole-project dependency and integrity view.

## Verification

~~~sh
python -m unittest tests.test_project_cli tests.test_project_atlas -v
python -m compileall -q reaper/project_cli.py reaper/project_atlas.py tests/test_project_atlas.py
~~~

Acceptance includes real import-edge rendering, source fingerprint visibility, deterministic HTML, HTML escaping, nested output creation, CLI integration and Atlas generation for both passing and failing project checks.
