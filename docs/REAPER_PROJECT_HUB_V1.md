# Reaper Project Hub v1

**Command:** python -m reaper project hub  
**Report:** reaper.project-hub.v1  
**Dashboard:** self-contained offline HTML  
**Implementation:** reaper/project_hub.py  
**Maturity:** first integrated read-only project overview

## Purpose

The Project Hub turns a directory of Reaper source modules into one inspectable project artifact. It joins existing capabilities instead of creating parallel parsers or package formats:

- the existing reaper.project/v1 manifest and non-executing import/type/effect check;
- the canonical import closure produced by ModuleLoader.scan_contracts;
- the package manager's reaper.package.json, reaper.lock.json and content-addressed SHA-256 identity;
- a bounded inventory of project-owned .rpr source files;
- a single offline HTML view and a machine-readable JSON report.

The project-check manifest and package manifest remain separate contracts because they have different responsibilities. The Hub reads both and presents their states side by side. It does not silently synthesize either manifest.

## Use

Run from the repository or pass a project directory:

    python -m reaper project hub ./examples/my-project

    python -m reaper project hub ./examples/my-project --json

    python -m reaper project hub ./examples/my-project --html

    python -m reaper project hub ./examples/my-project --html ./artifacts/project-hub.html

The HTML command without an output path writes .reaper/project-hub.html. The dashboard is a local HTML file. It has no CDN, remote font, external script, server, or network requirement. Its search field filters the rendered module list in the browser.

## Unified project view

The report contains:

| Section | Source of truth |
|---|---|
| Project identity | reaper.project.json name, otherwise directory name |
| Source inventory | bounded walk of regular .rpr files in the selected checkout |
| Import graph | existing project checker module records and resolved import paths |
| Entrypoints and effect closure | existing static type/effect analysis |
| Package identity | existing package manifest and package manager |
| Lock freshness | existing deterministic package lock verification |
| Integrity | existing canonical package tree, manifest and lock SHA-256 digests |
| Diagnostics | errors returned by the project and package contracts |

The import-graph nodes expose relative module path, source hash, size, local effects, imports, parser/type diagnostics and analysis status. Edges use project-relative node IDs. The checked graph may include modules under the installed Reaper standard library, identified with the reaper-stdlib/ prefix.

The project-check report adds optional modules and edges arrays without changing its existing required fields or report schema. Existing consumers that ignore unknown fields remain compatible.

## State model

- unconfigured: no reaper.project.json; source files can still be inventoried, but no import-closure pass is claimed.
- static-checked: the project manifest passes and no package manifest is present.
- package-unlocked: static validation and package manifest validation pass, but no lockfile is present.
- verified: static validation passes and the package lock exactly matches current package/dependency content.
- attention: static validation, package validation, or lock verification failed.

A missing package manifest is not an error. A missing project-check manifest is not reported as a successful static check. SHA-256 is an integrity identity, not publisher authentication or a proof of program correctness.

## Safety and boundaries

- The Hub never evaluates or executes .rpr code, build hooks, package hooks or external commands.
- The Hub delegates import parsing and type/effect analysis to the existing checker; it does not add a second parser.
- The inventory skips VCS metadata, generated/build/cache directories and symlinks. It is capped at 4096 regular .rpr files and 50000 visited filesystem entries.
- The package manager remains authoritative for package allowlists, local dependency resolution, lockfiles, and verified bundles.
- All project-controlled strings are HTML-escaped before rendering. The HTML output is written atomically and an output symlink is rejected.
- A clean report is a static snapshot. It does not certify native backend support, runtime execution, host capability admission, or the safety of arbitrary dynamic/native code.

## Verification

    python -m unittest tests.test_project_cli tests.test_project_hub -v
    python -m compileall -q reaper/project_cli.py reaper/project_hub.py tests/test_project_cli.py tests/test_project_hub.py
