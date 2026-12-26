# Reaper Loom v1 — Workspace Atlas

**Schema:** reaper.loom-workspace/v1  
**Report:** reaper.loom-report/v1  
**Implementation:** reaper/loom.py  
**CLI:** reaper loom build  
**Maturity:** deterministic workspace composition over the existing static project checker

## Purpose

A Reaper workspace often contains several separately valid project manifests and many .rpr modules. The project checker already validates one project's entrypoints, transitive import closure, static type diagnostics, effect closure, source digests and resource limits. Loom adds the missing portfolio-level view: it gathers those existing reports into one navigable workspace graph.

Loom is an orchestration and presentation layer, not another language frontend. It does not parse .rpr itself, alter language semantics, execute source, build native binaries, fetch dependencies or grant host capabilities.

## Workspace manifest

Create a reaper.loom.json file at the workspace root:

~~~json
{
  "schema": "reaper.loom-workspace/v1",
  "name": "Reaper Studio Workspace",
  "projects": [
    { "id": "language-core", "manifest": "language-core/reaper.project.json" },
    { "id": "studio-shell", "manifest": "studio-shell/reaper.project.json" }
  ],
  "limits": {
    "max_projects": 16,
    "max_total_modules": 2048,
    "max_total_source_bytes": 64000000
  }
}
~~~

Each project entry has a stable lowercase ID and a workspace-relative path to an existing reaper.project/v1 manifest. The referenced project manifest remains authoritative for its entrypoints, effect policy and local scan limits. The workspace schema rejects unknown keys, duplicate IDs, duplicate manifest paths, non-normalized paths, traversal and symbolic-link components.

Supported workspace limits:

| Limit | Default | Maximum |
|---|---:|---:|
| max_projects | 16 | 32 |
| max_total_modules | 2,048 | 4,096 |
| max_total_source_bytes | 64,000,000 | 256,000,000 |

If a workspace-wide budget is exhausted, remaining projects are recorded as not scanned rather than silently omitted.

## Build the atlas

From the repository root:

~~~sh
python -m reaper loom build examples/loom-workspace/reaper.loom.json
~~~

Or choose a destination:

~~~sh
python -m reaper loom build reaper.loom.json --out-dir .artifacts/loom
~~~

The command uses the existing check_project() implementation for every listed project, then writes:

- report.json — stable project/module nodes, entrypoint and import edges, per-project outcomes, effect summaries, source digests, aggregate counts and a workspace graph SHA-256;
- index.html — a self-contained offline dashboard with a dependency map, project status cards, module search and a module inspector.

The JSON graph is deterministic for the same project sources and manifests. The HTML has no external assets, network calls or runtime dependency. The generator escapes manifest and source-derived labels before embedding report data.

## Graph model

- Project nodes identify the child manifest and its current static-check result.
- Module nodes identify checked .rpr sources (and shared standard-library modules when present), including content digest, byte size, local effects and entrypoint status.
- Entrypoint edges connect a project node to each entrypoint module.
- Import edges preserve directed module relationships from the existing import graph.

The workspace digest covers the normalized report content and is not a build timestamp. Shared standard-library nodes are represented once in the composed graph.

## Verification

~~~sh
python -m unittest tests.test_loom tests.test_project_cli -v
python -m reaper loom build examples/loom-workspace/reaper.loom.json
~~~

The regression suite covers multi-project composition, deterministic graph identity, failed project visibility, path traversal, duplicate IDs/JSON keys, workspace resource limits, safe HTML data embedding and artifact output.

## Explicit boundaries

Loom's green state means the listed project manifests passed the existing static project checks within configured workspace limits. It does not imply that native compilation, test execution, debugger sessions, hardware access, deployment or runtime safety have been qualified. Those capabilities retain their existing owners and acceptance gates.

Loom does not replace reaper.project.json. One project manifest continues to describe one compilation/checking unit; reaper.loom.json groups those units into one visible workspace.
