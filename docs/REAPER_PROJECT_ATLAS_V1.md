# Reaper Project Atlas v1

**Contract:** `reaper.project-atlas.v1`  
**Input:** `reaper.project-check-report/v1`  
**Status:** local, offline dashboard projection over the existing project checker

## Purpose

Project Atlas turns the existing multi-file `.rpr` project check into one visible artifact. It does not introduce a second project manifest, build system, package manager, or runtime. `reaper.project.json` remains the project composition root; `reaper project check` remains the static-analysis authority.

## Use

```sh
python -m reaper project atlas path/to/reaper.project.json
python -m reaper project atlas path/to/reaper.project.json --output .reaper/atlas
python -m reaper project check path/to/reaper.project.json --json
```

The default output is `.reaper/atlas/` next to the manifest. Atlas writes two portable artifacts:

- `index.html` — self-contained interactive dashboard with module search/filter, selected-module detail, imports, local effects, diagnostics and graph fingerprint.
- `report.json` — normalized `reaper.project-atlas.v1` view model.

The dashboard has no CDN, remote font, telemetry, or network dependency. It does not execute analysed `.rpr` files. It is generated from the static import/effect/type-check report.

## Project model

The project checker exposes a normalized `modules` array. Each node contains a project-relative path, import references, source size, SHA-256, local effects, check state and entrypoint marker. Import references use the same path namespace, including `reaper-stdlib/` for packaged standard-library files. The existing graph hash remains the identity of the checked graph.

Atlas adds a product state (`READY` or `ATTENTION`) and aggregate counts. It intentionally does not infer build, test, release, native-backend or runtime readiness from successful static analysis.

## Reaper-native reference

`projects/reaper-atlas/` is a minimal multi-file Reaper project. Its `.rpr` sources split the module graph row and health policy into imported modules, making the relationships inspectable with the same project checker.

## Safety and boundaries

- Static analysis only; no program execution.
- Existing import-root confinement and source-budget checks remain authoritative.
- No external requests and no automatic opening of generated files.
- Source hashes are provenance hints, not signatures or trust grants.
- `READY` means the project-check report passed; it does not mean every compiler backend or runtime target is production complete.
