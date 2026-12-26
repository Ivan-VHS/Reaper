# Reaper Nexus v1

**Schema:** `reaper.nexus-report.v1`  
**Graph schema:** `reaper.nexus-module-graph.v1`  
**Status:** local snapshot generator and offline HTML dashboard  
**Entry point:** `python -m reaper nexus [workspace|source.rpr|manifest.json]`

## Purpose

Nexus gives Reaper one visible project artifact assembled from its existing project, source, module and compiler services. It does not introduce another language parser, project manifest, package manager, compiler, runtime or execution host.

The generated artifact set is:

- `index.html` — offline, interactive project overview and module inspector;
- `reaper-nexus.json` — machine-readable workspace snapshot;
- `module-graph.json` — separately consumable import graph.

The snapshot records source paths, sizes and SHA-256 digests; configured entry points; checked module metadata; import edges; static diagnostics; and a deterministic snapshot digest. It does not embed source contents.

## Inputs and compatibility

Nexus accepts:

1. a workspace directory containing the existing `reaper.project.json`;
2. a single supported `.rpr` source file;
3. an explicit project manifest JSON file.

The existing `reaper.project/v1` and `reaper.project.v2` schemas remain authoritative. Version 1 projects are validated through `reaper.project_cli.check_project`; version 2 projects are loaded with `reaper.platform_v2.environment.Workspace` and checked using the Platform v2 compiler. A directory without a manifest is indexed; only a conventional `main.rpr` is treated as an implicit entry point. Nexus never guesses an entry point from an arbitrary library file.

The import graph is scanned with the existing Reaper module parser and type checker. The project-bound loader restricts imported modules to the selected workspace and packaged Reaper standard library, and retains configured resource limits.

## Safety and determinism

- Source inspection is static; no `.rpr` program is run.
- Workspace and manifest paths are resolved before processing.
- Source inventory does not follow symbolic links.
- Imports are root-confined through the existing bounded project module loader.
- JSON duplicate keys are rejected by the Nexus manifest preflight.
- Source inventory ignores common generated and dependency directories and is capped at 5,000 files.
- Each inventory source is capped at 2 MB, the inventory is capped at 5,000 source files and 64 MB total, and project graph limits continue to come from the selected project contract or existing defaults.
- Artifact writes use same-directory temporary files and atomic replacement.
- Snapshot hashing uses canonical JSON with sorted keys and no generation timestamp, so unchanged inputs produce the same digest.

## CLI

~~~sh
python -m reaper nexus .
python -m reaper nexus path/to/main.rpr
python -m reaper nexus path/to/reaper.project.json --out build/reaper-nexus
python -m reaper nexus . --json
~~~

The default artifact directory is `<workspace>/build/reaper-nexus`. Open `index.html` in a local browser. The dashboard has no remote assets, server, telemetry or network dependency. Reaper Studio exposes the same operation through its Nexus toolbar button, top navigation, command palette and File menu; it generates the snapshot for the open project and opens the local dashboard.

Exit codes: `0` means a project is ready or an unconfigured source directory was successfully indexed; `1` means the snapshot was generated but compiler or graph checks found issues; `2` means the input or artifact operation could not be processed.

## Ownership boundaries

- Reaper language and existing compilers own syntax and semantics.
- The existing project manifests own entry point and runtime policy.
- The existing module loader owns import resolution and cycle detection.
- Nexus owns aggregation, presentation and deterministic evidence packaging.
- Reaper Studio may consume the JSON snapshot in a later UI binding; it must not reimplement parsing or type checking.

Nexus does not claim to build a native executable, resolve packages, run tests, produce debug sessions or qualify native backend support. Those statuses remain separate and must be backed by their existing services and evidence.
