# Reaper Loom v1 — Workspace Atlas

**Workspace schema:** reaper.loom-workspace.v1  
**Report schema:** reaper.loom-report.v1  
**Canonical policy:** domains/loom/atlas.rpr  
**Native graph dependency:** frameworks/Shinnn/src/graph.rpr  
**Build entrypoint:** examples/reaper_loom_build.rpr  
**Offline dashboard:** tools/reaper-loom-dashboard.html

## Purpose

Reaper Loom gives a multi-module Reaper workspace one visible, inspectable identity. It brings the declared project registry, .rpr module catalogue, entrypoints and import relationships together as a single graph report. The graph can be explored as a local HTML dashboard, while the report remains ordinary JSON that other Reaper tools can consume.

Loom is deliberately implemented in Reaper. It reuses the existing Shinnn graph contract for duplicate/endpoint/cycle validation and dependency-first ordering. There is no second graph engine and no new Python implementation.

## What is part of v1

- A versioned workspace JSON schema and Reaper-native domain validator.
- Explicit project and .rpr module records with declared entrypoints, project dependencies, module imports and roles.
- Bounded graph composition with duplicate, missing-reference, path-shape, cycle and resource-limit rejection.
- A deterministic dependency-first node order.
- A JSON report with project/module records, typed edge kinds, graph nodes, dependency order and summary counters.
- A self-contained offline dashboard with a dependency map, search, project registry, node inspector and dependency-order view.
- Positive and negative conformance cases authored in .rpr.

## Workspace descriptor

The starter workspace lives at examples/reaper_loom_workspace.json:

~~~json
{
  "schema": "reaper.loom-workspace.v1",
  "name": "Reaper Language Workbench",
  "projects": [
    {
      "id": "reaper-foundation",
      "name": "Reaper Language & Studio",
      "depends_on": [],
      "entrypoints": ["loom-atlas", "studio-backend"],
      "modules": [
        {
          "id": "loom-atlas",
          "path": "domains/loom/atlas.rpr",
          "role": "workspace-domain",
          "imports": ["shinnn-graph"]
        },
        {
          "id": "shinnn-graph",
          "path": "frameworks/Shinnn/src/graph.rpr",
          "role": "dependency-graph",
          "imports": []
        }
      ]
    }
  ]
}
~~~

The real example contains two projects and a broader set of existing modules. Each project record contains:

| Field | Meaning |
|---|---|
| id | Stable workspace-local project identifier |
| name | Human-readable project name |
| depends_on | Other project IDs required by this project |
| entrypoints | Module IDs exposed as project entrypoints |
| modules | Explicit .rpr module inventory |

Each module contains an identifier, workspace-relative .rpr path, responsibility/role and direct imported module IDs. An import must refer to another module declared in the same project. Project dependencies must refer to another declared project.

Optional workspace budgets are max_projects, max_modules and max_edges. Defaults are 16, 192 and 1,024; hard ceilings are 32 projects, 224 modules and 2,048 edges. The schema is published in schemas/reaper-loom-workspace.v1.schema.json.

## Generate the JSON report

From the repository root, run the existing Reaper CLI against the builder script:

~~~sh
reaper examples/reaper_loom_build.rpr
~~~

The script reads examples/reaper_loom_workspace.json, calls loom_workspace_report, checks the returned report contract, and writes:

~~~text
reaper-loom-report.json
~~~

The report contains:

- projects — declared projects, entrypoints, module counts and project dependencies;
- modules — module IDs, project IDs, declared paths, roles, entrypoint flags and imported module IDs;
- nodes — canonical project/module graph identities;
- edges — directed import, entrypoint and project-dependency relationships;
- dependency_order — deterministic dependency-first node ordering;
- summary — project, module, edge and entrypoint counts;
- graph_validation — must be passed for a report produced by the successful builder.

The graph convention is consumer → prerequisite. Therefore prerequisites appear before consumers in dependency_order.

## Open the visual atlas

Open tools/reaper-loom-dashboard.html in a browser. Choose **Load report JSON** and select reaper-loom-report.json, or drag the report file onto the dashboard.

The dashboard runs locally. It has no CDN, web font dependency, remote API or network request. It uses browser-side JSON parsing and DOM text nodes to display the supplied report. The source files are not changed.

## Conformance

Run the Reaper-native fixture from the repository root:

~~~sh
reaper tests/loom_conformance.rpr
~~~

The fixture covers a valid workspace, exact graph counts, dependency-first order, cycles, missing imports, parent path traversal, duplicate module/project IDs, missing project dependencies, resource budgets and invalid report states.

## Explicit v1 boundary

**Loom v1 is a declared registry and graph composer, not an automatic source crawler.**

It validates the structure and relationships supplied by reaper_loom_workspace.json. It does not:

- walk the repository or automatically discover .rpr files;
- check that every declared path exists on disk;
- parse a module's source to discover imports or verify that declared imports match its import statements;
- compile, type-check, run or test the listed modules;
- prove that a module is implemented or runtime-ready;
- create or modify projects, source files or build outputs (other than the JSON report).

The dashboard shows the declared architecture, not a verified build or runtime health status. Keep the workspace descriptor aligned with actual source changes. The next meaningful expansion is a Reaper-native, bounded source import-index capability that can compare declared edges with parsed .rpr imports. It should reuse the canonical lexer/parser and preserve capability boundaries; this v1 does not simulate that functionality.

Loom does not replace existing project manifests, Studio services, the compiler, LSP/DAP or the test system. It supplies the missing shared map over those separately owned components.
