# Reaper Project Atlas v1

**Schema:** reaper.project-atlas/v1  
**Input:** reaper.project/v1  
**Checker:** reaper.project-check-report/v1  
**Implementation:** reaper/project_atlas.py  
**Command:** python -m reaper project atlas

## Purpose

Project Atlas gives a Reaper project one visible, deterministic identity. It joins the existing project manifest, parser-derived import closure, static type-check result, inferred effect perimeter, exported symbols and file-format metadata into one read-only project artifact.

It is an integration layer, not a second parser or compiler. It reuses the existing project checker and file-format registry. It introduces no new source syntax, runtime behavior, build claim or capability grant.

## Generate the artifact

From the repository root:

    python -m reaper project atlas path/to/reaper.project.json
    python -m reaper project atlas path/to/reaper.project.json --output build/project-atlas.html
    python -m reaper project atlas path/to/reaper.project.json --format json --output build/project-atlas.json

The default artifact is build/project-atlas.html. It is a single offline HTML file with a module inventory, dependency edges, project status, entrypoints, effects, exported symbols and source hashes. Its module table has a local search filter and uses no remote scripts, stylesheets, fonts or services.

The JSON form is the machine-readable reaper.project-atlas/v1 envelope. Both forms are deterministic for unchanged manifest and source content. There is no generated timestamp in the identity.

## What is combined

| Existing source of truth | Atlas projection |
|---|---|
| reaper.project.json | Project identity, manifest digest and entrypoints |
| Reaper parser / ModuleLoader | Directed module dependency edges |
| Static TypeChecker | Module status and diagnostic records |
| Effect analysis | Local and transitive effects, denied effects |
| Export analysis | Public symbol names and signatures |
| reaper.file_formats | Candidate format, family, kind and backend |
| SHA-256 source records | Stable per-module and graph identity |

Every .rpr module is identified by its project-relative path. Packaged standard-library modules use the explicit reaper-stdlib/ prefix. Absolute workstation paths are not stored in the Atlas document.

## Trust and maturity

Project Atlas is non-executing. It parses, checks and describes files; it does not run Reaper code, invoke a native toolchain, build an executable, discover or run tests, or authorize host effects. A file-format descriptor identifies a candidate format handler, not verified content validity.

A blocked project still produces an Atlas when the manifest and source graph can be inspected. Diagnostics and denied effects remain visible, and the command exits with a failing status. A malformed or unsafe manifest fails closed before writing an artifact.

The artifact writer refuses symbolic-link destinations and refuses to overwrite the project manifest or any discovered source module. Output is written atomically in the destination directory.

## Verification

Run the focused checks:

    python -m unittest tests.test_project_cli tests.test_project_atlas -v
    python -m compileall -q reaper/project_cli.py reaper/project_atlas.py tests/test_project_atlas.py

Project Atlas does not replace the Reaper Studio editor, Studio backend, or project check command. It makes their existing language and project facts visible as one portable project map. Studio rendering can consume this versioned envelope in a later host integration without changing the project manifest or language grammar.
