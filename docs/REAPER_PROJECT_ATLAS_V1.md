# Reaper Project Atlas v1

**Contract:** \`reaper.project-atlas/v1\`  
**Input:** \`reaper.project/v1\`  
**Outputs:** standalone HTML explorer + deterministic JSON sidecar  
**Status:** implemented read-only project-inspection utility; Studio embedding is a later host integration.

## Purpose

Project Atlas turns a multi-file Reaper project into one portable artifact. It joins the manifest, entrypoints, imported \`.rpr\` modules, exports, local and transitive effects, source hashes, static diagnostics and module relationships in one navigable map.

It is an integration layer over the existing project checker and module loader. It does not introduce a second compiler, language grammar, runtime, dependency resolver or permission model.

## Usage

From the repository root after installing the package:

~~~sh
python -m pip install -e .
reaper-atlas ./path/to/reaper.project.json
~~~

Choose the generated HTML location explicitly:

~~~sh
reaper-atlas ./path/to/reaper.project.json --output build/project-atlas.html
~~~

The command writes two files by default:

- \`reaper-atlas.html\` — an offline explorer with a dependency graph, module search, module inspector, status indicators, effect summary and project diagnostics.
- \`reaper-atlas.json\` — the machine-readable \`reaper.project-atlas/v1\` envelope.

The module form is also available without installing the console script:

~~~sh
python -m reaper.project_atlas ./path/to/reaper.project.json --output build/project-atlas.html
~~~

## What the Atlas connects

Each module record carries a project-relative identifier, source SHA-256, size, entrypoint marker, static-check state, local effects, imports, exported declarations and diagnostics. Import edges are explicit \`from\` / \`to\` records. The project summary carries the transitive effect closure and the project's denied effects.

The HTML is self-contained. It uses no remote fonts, JavaScript packages, image services or network calls. Selecting a graph node or inventory row opens the module inspector; the search field filters both the graph and inventory.

The integrity fingerprint is SHA-256 over canonical JSON containing the manifest hash, normalized relative module paths, source hashes, module metadata, edges, policy effects and check results. It does not include the absolute checkout directory, so identical project content produces the same fingerprint when checked out under a different parent directory.

## Trust and maturity boundaries

- The existing \`check_project()\` result remains the authority for pass/fail status.
- Atlas materialization reuses the same bounded \`_ProjectModuleLoader\` with the same allowed roots: the project and the installed Reaper standard library.
- The input manifest, module count, per-source size, total-source size and import depth remain governed by the existing project limits.
- No \`.rpr\` source is executed. No shell, process, device, filesystem host capability or native compiler is invoked.
- The output writer uses same-directory temporary files and atomic replacement. It refuses to overwrite the manifest, a discovered project source module or an installed standard-library source.
- \`PASS\` means the existing static project check passed. \`ATTENTION\` means static errors or an Atlas graph-materialization issue were found; the CLI returns exit code 1 while still writing the available evidence.
- A clean Atlas is not proof of native backend parity, a successful binary build, runtime isolation, debugger availability or hardware qualification.

The HTML file is suitable as a portable review artifact now. A future Reaper Studio page can consume the JSON envelope as a read-only projection, but the current increment does not claim that the native Studio host has embedded this view or bound new build/debug services.

## Verification

~~~sh
python -m unittest tests.test_project_atlas tests.test_project_cli -v
python -m compileall -q reaper/project_atlas.py tests/test_project_atlas.py
~~~

The focused tests cover graph nodes and edges, checkout-independent fingerprints, HTML payload escaping, paired HTML/JSON output, source-overwrite prevention and the command-line entry point.
