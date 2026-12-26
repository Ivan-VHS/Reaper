# Reaper Nexus — Project Atlas v1

**Command:** reaper project atlas  
**Output:** one portable, self-contained HTML file  
**Input:** an existing reaper.project.json project manifest

## Why it exists

Reaper projects are assembled from .rpr language modules, imports, entrypoints and effect contracts. The existing project checker already validates that structure, but its terminal report is not a convenient artifact for exploring a large codebase. Project Atlas turns the same static report into a navigable project map.

It does not create a second manifest format or a second parser. It is a presentation layer over reaper.project/v1 and the existing project checker.

## Use

From the project root:

~~~sh
python -m reaper project check reaper.project.json
python -m reaper project atlas reaper.project.json
~~~

The default output is reaper-atlas.html beside the manifest. Choose another destination with:

~~~sh
python -m reaper project atlas reaper.project.json --output build/reaper-atlas.html
~~~

For automation or other tooling, print the normalized static report as JSON:

~~~sh
python -m reaper project atlas reaper.project.json --json
~~~

The command exits with 0 when the configured static checks pass and 1 when they fail. When a manifest or source graph is invalid, Atlas still produces a diagnostic page when the output can be written.

## What the artifact shows

- Project state, entrypoint count, modules in the transitive import closure, and scanned source bytes.
- Each entrypoint, its module count, effect closure and pass/fail result.
- A searchable module atlas with direct import links, local effects, source size, static-check state and source SHA-256.
- Project diagnostics and denied effect policy.
- The deterministic project graph fingerprint.

The project-check report now includes a normalized modules map as an additive field. Project-relative modules keep their relative paths; installed standard-library modules use the reaper-stdlib/ prefix. Imports use the same normalized names, so the HTML page can link between modules without embedding machine-specific absolute paths.

## Safety and scope

Atlas calls the existing bounded project checker. It parses and statically type-checks entrypoints and their transitive imports; it does **not** execute .rpr source, invoke a native compiler, load plugins, access devices, or grant host capabilities. It has no external web assets or runtime network dependency.

The map is the checked import closure, not a claim that every .rpr file anywhere in a repository is reachable or valid. Add intended application entrypoints to reaper.project.json to bring them into the project contract. The effect closure is static analysis evidence, not a runtime sandbox certification.

## Verification

~~~sh
python -m unittest tests.test_project_cli tests.test_project_atlas -v
python -m compileall -q reaper/project_cli.py reaper/project_atlas.py tests/test_project_atlas.py
~~~
