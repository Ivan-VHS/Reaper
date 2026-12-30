# Reaper Loom v1

**Status:** first integrated project-atlas implementation  
**Owner:** Reaper project/toolchain  
**Source of truth:** the existing \`reaper.project/v1\` manifest  
**Generated artifact:** self-contained \`reaper-loom.html\`

## Purpose

Reaper Loom turns a multi-file Reaper project into one navigable, portable view. It exposes the relationships between \`.rpr\` entrypoints and imported modules, inferred local effects, validation findings, source hashes and a project integrity fingerprint.

Loom is an integration surface, not a second language service. It reuses the existing project checker and \`ModuleLoader.scan_contracts\`; it does not add another lexer, parser, type checker, module registry or project manifest.

## User workflow

From the project root:

~~~sh
python -m reaper project check reaper.project.json
python -m reaper project loom reaper.project.json
~~~

The second command writes:

~~~text
build/reaper-loom.html
~~~

Choose another destination with \`--output PATH\`, or use \`--json\` to print a machine-readable generation envelope while still writing the HTML artifact.

The HTML is self-contained and works offline. Its module filter and dependency links are local interactions; it does not load third-party scripts, stylesheets, fonts, images or telemetry.

## What the atlas contains

- Project and entrypoint summary.
- Normalized module inventory, including project modules and imported Reaper standard-library modules.
- Directed import relationships, navigable between module cards.
- Per-module source SHA-256, byte size, local inferred effects and parser/type-check status.
- Project effect closure and denied-effect policy findings.
- A portable Loom fingerprint derived from normalized relative module paths, source hashes, imports, effects, entrypoint status and policy.

## Integrity semantics

The existing \`graph_sha256\` field remains unchanged for compatibility with earlier project-check consumers.

The new \`loom_sha256\` field is calculated from the normalized, path-independent atlas payload. Repeated inspection of the same project content and policy yields the same fingerprint when the checkout is moved to another directory.

The fingerprint is an integrity identifier for comparison and change detection. It is **not** a digital signature, provenance certificate, attestation or proof that a build was executed.

## Safety and maturity boundary

Loom calls the existing non-executing project checker. It parses and statically checks the source graph; it does not execute \`.rpr\` programs, run tests, invoke a native compiler, link binaries or grant capabilities.

A green atlas therefore means that the configured project graph passed the current static project checks. It does not mean that every module is supported by every VM/native backend or that a packaged application is release-ready.

The existing \`reaper.project/v1\` manifest remains authoritative. Its path confinement, source-size limits, import-depth limits, module limits and denied-effect checks continue to apply.

## Acceptance tests

~~~sh
python -m unittest tests.test_project_cli -v
python -m reaper project check examples/flow.rpr
~~~

The project tests cover normalized graph records, import links, deterministic HTML, metadata escaping, visible policy failures and fingerprint stability across checkout roots.
