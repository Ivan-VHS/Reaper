# Reaper Atlas v1

**Command:** `reaper project atlas`  
**Input contract:** `reaper.project/v1`  
**Analysis source:** the canonical, non-executing Reaper project checker  
**Output:** a dependency-free HTML project artifact

## Purpose

Reaper Atlas turns a multi-file Reaper project into one visible, portable artifact. It connects declared entry points, imported `.rpr` modules, exported symbols, local effects, static-check results and source fingerprints in one navigable view.

Atlas is a presentation of the existing project-analysis graph. It does not add a second parser, infer dependencies from filenames, or draw illustrative links that are not present in the import graph.

## Generate an artifact

From the Reaper repository or an installed Reaper environment:

~~~sh
python -m reaper project atlas examples/project-atlas/reaper.project.json
python -m reaper project atlas examples/project-atlas/reaper.project.json --output build/reaper-atlas.html
~~~

The default output is `build/reaper-atlas.html`. The file is self-contained: styles, graph layout, interaction code and the bounded analysis report are embedded in the document. Open it locally in a browser or share the HTML file with a reviewer.

The command runs the existing static project checker first. If the manifest is valid but source analysis fails, Atlas still records the failed state and its diagnostics in the generated artifact, and the command exits non-zero. A malformed or unsafe manifest is rejected before an artifact is written.

## What the artifact shows

- **Project identity and evidence:** checker result, declared entry points, module count, source footprint and a deterministic graph fingerprint.
- **Dependency field:** directed import edges from an entry point to the modules it imports. Nodes can be selected, searched and filtered to failed modules.
- **Module inspector:** portable module path, project/standard-library origin, imported modules, exported names, local effects and source SHA-256.
- **Project policy:** aggregate transitive effect closure and effects denied by the manifest.
- **Diagnostics:** errors from the actual static-analysis report, not synthetic health indicators.

Project files are identified relative to the manifest root. Standard-library modules use the `@stdlib/` prefix. This keeps the graph understandable and avoids embedding the local checkout path in module identifiers.

## Fingerprint and reproducibility

The Atlas fingerprint is SHA-256 over a canonical JSON representation of the portable module graph, entry-point results and module metadata. JSON keys are sorted and compactly encoded before hashing. Absolute checkout paths and per-run manifest locations are excluded from the fingerprint.

The digest identifies the analyzed project graph and source metadata; it is not a cryptographic signature, compiler build receipt, release attestation or proof that a generated binary is reproducible.

## Safety and boundaries

- Atlas uses the Reaper project checker's bounded import traversal, path confinement, source-size/module limits, parsing and type analysis.
- No Reaper source is executed. No native compiler, shell, device, network or package installation is invoked.
- The HTML artifact loads no remote fonts, scripts, stylesheets or images.
- Source-derived strings are rendered as text. The embedded JSON escapes HTML-significant characters before it is placed in the document.
- The generated report contains the analyzed import closure, not every unreferenced file that happens to exist in the project directory.

Atlas is a project-understanding and review surface. It is not a build system, test runner, debugger, package manager or replacement for Reaper Studio. A successful static check means the declared source graph passed the current checker; it does not imply that a native target was built or that a runtime artifact was produced.

## Verification

The focused regression suite is:

~~~sh
python -m unittest tests.test_project_cli -v
python -m compileall -q reaper/project_cli.py reaper/project_atlas.py tests/test_project_cli.py
~~~

Coverage includes portable graph identifiers and imports, exported symbols, checkout-independent graph fingerprints, HTML output generation and escaping of untrusted project metadata.
