# Reaper Loom v1

**Status:** implemented project-inspection layer  
**CLI:** `reaper loom`  
**Project contract:** existing `reaper.project/v1`  
**Output:** deterministic, self-contained HTML project passport

## Purpose

Reaper Loom turns a multi-file Reaper project into one inspectable artifact. It does not replace the project manifest, module loader, parser, type checker, or compiler. It composes their existing evidence into a single project view.

The first increment provides three connected pieces:

1. **Project graph** — normalized module nodes and import edges extracted from the existing non-executing project scan.
2. **Integrity passport** — static analysis outcome, entrypoints, inferred effect closure, per-module source digests, and the graph fingerprint.
3. **Offline dashboard** — one HTML file with module cards, dependency flow, filter, effect summary, errors, and project status.

The dashboard is generated locally and has no CDN, fonts, server, external JavaScript, or source execution.

## Existing authority and data flow

`
reaper.project.json
    -> reaper.project/v1 manifest validation
    -> bounded ModuleLoader.scan_contracts()
    -> parser + type checker for each .rpr module
    -> project import graph + effect closure
    -> deterministic graph fingerprint
    -> Reaper Loom report
    -> offline HTML passport
`

The project manifest remains the canonical project descriptor. Loom deliberately does not introduce a competing `.loom` manifest or a second module resolver.

The report extends the existing `reaper.project-check-report/v1` shape with:

- `modules`: normalized, project-relative module records;
- `edges`: directed import relationships with `from` and `to` paths.

Each module record includes its source SHA-256, byte size, imports, exports, inferred local effects, and analysis status. Standard-library modules are labeled under `reaper-stdlib/`.

## Commands

Validate a project directory:

`sh
python -m reaper loom check examples/loom-starter
`

Emit the complete machine-readable report:

`sh
python -m reaper loom check examples/loom-starter --json
`

Generate the visible project passport:

`sh
python -m reaper loom passport examples/loom-starter --output build/reaper-loom.html
`

The passport command writes an HTML report even when validation finds errors, so the artifact can explain why a project is not ready. Its exit code remains non-zero when the project fails validation. Loom refuses to overwrite the selected project manifest or an existing `.rpr` file.

## Security and determinism

- Project scanning is static; Reaper source is never executed.
- Import confinement and source/resource limits remain enforced by `check_project`.
- The dashboard is self-contained and uses DOM text nodes for project-controlled values.
- Embedded JSON escapes HTML-significant characters to prevent project names and paths from becoming executable markup.
- The dashboard has no generation timestamp, remote assets, or random identifiers. Identical report data produces identical passport bytes.
- The graph fingerprint is the existing project checker fingerprint. Loom does not claim that it is a signed build attestation.

## Deliberate boundaries

Loom v1 does not claim to compile or link the full project as one executable, resolve remote packages, manage binary assets, create a lockfile, sign releases, or certify native backend parity. Those capabilities require their own explicit contracts and evidence.

The current project checker validates the source entrypoints and their confined import closure. Asset catalogs, resource bundling, compiler-wide multi-module linking, and release signing remain future stages.

## Acceptance criteria

- A valid project produces a report with a stable set of normalized module nodes and directed import edges.
- A valid project passport includes project identity, module/edge counts, source footprint, per-module hashes, entrypoints, effects, and graph fingerprint.
- Invalid projects still produce an explanatory passport and a failing exit code.
- A project-controlled string cannot inject executable HTML into the dashboard.
- Generating a passport does not execute any `.rpr` source.
- Existing `reaper project check` behavior and schema remain backward compatible.
