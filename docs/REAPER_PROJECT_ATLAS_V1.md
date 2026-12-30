# Reaper Project Atlas v1

Document schema: reaper.project-atlas/v1
Source contract: reaper.project/v1
Status: read-only project visualization generated from the static project checker

## Purpose

Project Atlas turns a checked multi-file Reaper project into one portable view. It uses the existing project manifest, parser, import resolver, static type analysis, effect closure and source fingerprints. It does not introduce another project format or compiler.

The HTML artifact is self-contained: no server, CDN, external font, telemetry or network access is required.

## Generate

Run the checked-in starter project from the repository root:

~~~sh
python -m reaper project check examples/project-atlas/reaper.project.json
python -m reaper project atlas examples/project-atlas/reaper.project.json
~~~

The second command writes reaper-atlas.html beside the manifest. Open that file in a browser to inspect the starter project's two-module dependency graph. It does not overwrite an existing file unless --force is supplied.

Choose an explicit output path:

~~~sh
python -m reaper project atlas reaper.project.json --output build/project-atlas.html
python -m reaper project atlas reaper.project.json --format json
python -m reaper project atlas reaper.project.json --format json --output build/project-atlas.json
~~~

A failed static check still produces an atlas when the manifest can be read. The command returns a non-zero exit code so CI can block on the same evidence.

## What the atlas connects

- Entry points declared by the project manifest.
- Reaper source modules discovered through the real transitive import graph.
- Import edges, including the packaged standard-library boundary.
- Per-module source hash, size, import count and local effects.
- Project-wide effect closure and denied-effect policy.
- Static-check result, diagnostics and deterministic graph fingerprint.

It is a view of the manifest's declared project scope, not a crawler of every .rpr file anywhere on disk. Add a source file to an entry point's import closure or declare it as an entry point before expecting it in the atlas.

## Safety and scope

Project Atlas reuses reaper project check. It does not execute .rpr programs, compile native artifacts, install packages, grant host capabilities, mutate source files or claim that runtime behavior has been proven. The graph represents statically resolved imports only.

The generated JSON uses reaper.project-atlas/v1. The original reaper.project/v1 manifest remains unchanged.
