# Reaper Project Check v1

**Contract:** `reaper.project/v1`
**Report:** `reaper.project-check-report/v1`
**Status:** first static project-validation slice

## Purpose

A Reaper project can consist of several `.rpr` modules. Checking one file at a time does not establish that the whole project has a valid import closure, that its imported modules are type-correct, or that the closure respects a project-specific effect policy.

The project checker adds one read-only command:

~~~sh
python -m reaper project check path/to/reaper.project.json
python -m reaper project check path/to/reaper.project.json --json
~~~

It parses each entrypoint and its transitive imports, runs the existing static type checker through `ModuleLoader.scan_contracts`, computes the effect closure and emits a deterministic report. It does **not** execute a Reaper program, invoke a native compiler, access a device, or grant host capabilities.

## Visual project artifact

The same static report can be turned into a portable, interactive project map:

~~~sh
python -m reaper project atlas path/to/reaper.project.json
python -m reaper project atlas path/to/reaper.project.json --output build/reaper-atlas.html
~~~

See [Reaper Atlas v1](REAPER_PROJECT_ATLAS_V1.md) for its module graph, export/effect inspector, evidence view, portability and security contract. Atlas does not introduce a second parser: it consumes the existing project-check result and preserves a failing check as a failing artifact/exit status.

## Manifest

~~~json
{
  "schema": "reaper.project/v1",
  "name": "Offline Game Policies",
  "entrypoints": [
    "policy/combat_policy.rpr",
    "policy/round_director_policy.rpr"
  ],
  "policy": {
    "deny_effects": ["network", "process", "device", "native", "unsafe"]
  },
  "limits": {
    "max_entrypoints": 32,
    "max_modules": 256,
    "max_source_bytes": 2000000,
    "max_total_source_bytes": 16000000,
    "max_import_depth": 64
  }
}
~~~

Paths are normalized and project-relative. Entry points and imported project modules must resolve beneath the manifest directory. Imports from the installed Reaper standard library are allowed; arbitrary filesystem imports and traversal outside those roots are rejected. Symlinks are resolved before the boundary check.

The manifest supports per-project limits for entrypoint count, import-closure module count, source bytes per module, total source bytes, and import depth. Module count and aggregate bytes are charged before each newly discovered source file is read, so a rejected graph cannot force an unbounded scan before the limit is reported. Unknown fields, unknown effect names, duplicate entrypoints, malformed JSON, missing sources, import cycles and limit violations fail closed.

## Effect policy

The `deny_effects` array is checked against the transitive function-level effect closure reported by the existing static analyzer. For an offline game, deny `network` and any other host effect that is outside the intended local runtime contract. The checker reports static requirements; it does not execute source, prove arbitrary dynamic host code safe, or replace the runtime's own capability admission.

Local save files and replay files may legitimately use a host-owned filesystem adapter. The project should deny `filesystem` only when its own design requires a pure, data-only policy pack.

## Report and verification

The JSON report includes the project name, each entrypoint, its transitive module count, effect closure, module source hashes, total source bytes, and a deterministic graph digest. The report also exposes optional project-relative module nodes and resolved import edges for tooling such as Reaper Project Hub; these are derived from the same checked ModuleLoader graph, not a second parser. Human-readable output ends with:

- `REAPER_PROJECT_CHECK_V1:PASS`
- `REAPER_PROJECT_CHECK_V1:FAIL`

Focused regression tests cover an ordinary import graph, transitive effect denial, entrypoint traversal, duplicate entrypoints, imported path escape, cycles, module-count admission during scanning, and total-source budget enforcement.

Run:

~~~sh
python -m unittest tests.test_project_cli -v
python -m compileall -q reaper/project_cli.py tests/test_project_cli.py
~~~

## Scope boundary

This is a static project-verification feature, not a package manager, build system, runtime sandbox, module downloader, or replacement for the existing language compiler. It deliberately introduces no new syntax, Semantic Core form, IR opcode, native intrinsic, network API or game runtime dependency.
