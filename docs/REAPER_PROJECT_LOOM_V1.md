# Reaper Project Loom v1

**Contract:** \`reaper.project-loom/v1\`  
**CLI:** \`python -m reaper project loom\`  
**Status:** first integrated, read-only project assembly view

## Purpose

A Reaper application is rarely one source file. A working project can span entrypoints, imported \`.rpr\` modules, effect policies, package dependencies, lockfiles, tests, documentation, build configuration and CI workflows. Project Loom collects those separate signals into one inspectable artifact.

It does not introduce a competing project or package format. It composes the existing contracts:

- \`reaper.project.json\` — language entrypoints, import-closure limits and denied effects.
- \`reaper.package.json\` + \`reaper.lock.json\` — package identity, dependency graph and content integrity.
- The existing project checker — parsing, static type analysis, effect closure and source hashes.
- The existing package verifier — lock freshness, package graph and content-tree digest.
- Local inventory — source files, tests, documentation, CI workflows and build configuration.

## Use

Generate a machine-readable map:

\`\`\`sh
python -m reaper project loom .
python -m reaper project loom . --format json --output build/project-loom.json
\`\`\`

Generate a self-contained visual report:

\`\`\`sh
python -m reaper project loom . --format html --output build/project-loom.html
\`\`\`

Open the HTML file in a browser. It contains its own styling and SVG module graph; it does not load remote scripts, fonts, images or services.

## What the artifact contains

The JSON report uses the stable \`reaper.project-loom/v1\` schema and includes:

- project identity and an explicit overall state;
- language-manifest status, declared entrypoints, transitive module count, source bytes, effect closure and graph digest;
- module graph nodes, typed import edges, source hashes, local effects and static-analysis results;
- source files outside the declared import closure, reported as unreferenced rather than automatically treated as defects;
- package manifest/lock status, package version, dependency count, lock digest and verified tree digest when available;
- counts and paths for tests, documentation, CI workflows and build configuration;
- explicit statements that source was not executed and no host commands or compiler were invoked.

The HTML view presents the same evidence as a module constellation, integrity table, import-edge table and evidence summary. The dark black/white/yellow surface follows Reaper's shared high-contrast visual identity.

## Status semantics

| State | Meaning |
|---|---|
| \`verified\` | A declared language project passed the existing static project checker; a configured package lock also passed verification. |
| \`needs_attention\` | A package manifest exists but its lockfile is missing. |
| \`blocked\` | The language project check or configured package integrity check failed. |
| \`inventory_only\` | The folder was inventoried, but no language project manifest was declared. This is not a compiler-success claim. |

Optional evidence such as tests, documentation, CI and build files is reported as present or missing. Presence is not confused with execution: Loom does not claim that tests passed or that a workflow is green merely because the corresponding files exist.

## Boundaries

- No \`.rpr\` program is executed.
- No compiler, test runner, Git command, shell command, network client or package installer is invoked.
- Language semantics remain owned by the existing project checker and Reaper compiler.
- Package integrity remains owned by the existing package manager.
- Inventories skip symlinks and bounded generated/vendor directories; oversized directory trees are rejected rather than scanned without limit.
- The report is a derived view. It does not replace source manifests, package locks, project contracts or build outputs.

## Verification

Focused tests cover module graph composition, package lock absence, invalid manifests, inventory-only workspaces, HTML escaping and atomic report writing.

\`\`\`sh
python -m unittest tests.test_project_cli tests.test_project_loom -v
python -m compileall -q reaper/project_cli.py reaper/project_loom.py tests/test_project_loom.py
\`\`\`

A report state is evidence from the local checks that were actually run at generation time; the existence of the report itself is not a permanent guarantee that the project has not changed.
