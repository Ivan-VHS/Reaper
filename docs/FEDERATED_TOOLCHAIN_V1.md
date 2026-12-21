# VHS Federated Toolchain v1

The federation gives Reaper, Pytyliki and OPlague one deterministic verification entry point while keeping their implementation languages and ownership boundaries intact.

## Run from a Reaper checkout

Place the three repositories beside one another:

    workspace/
      Reaper/
      Pytyliki/
      OPlague/

Run the complete matrix:

    python tools/federated_toolchain.py

Use explicit roots when the repositories are elsewhere:

    python tools/federated_toolchain.py --reaper /work/Reaper --pytyliki /work/Pytyliki --oplague /work/OPlague

Useful modes:

    python tools/federated_toolchain.py --dry-run --json
    python tools/federated_toolchain.py --project reaper --project pytyliki
    python tools/federated_toolchain.py --jobs 1 --timeout 2400

Project concurrency is bounded to 1–3 and defaults to 2. Each project runs its stages serially; CMake builds use at most two build workers to avoid uncontrolled CPU oversubscription.

## Component contracts

Each repository owns .vhs/toolchain.json with schema vhs.component-toolchain.v1. Stage commands are argument arrays, never shell strings. The runner accepts only the {root}, {python} and {build_dir} placeholders. Working directories must remain inside the owning repository. Stage dependencies are explicit; a failed dependency causes downstream stages to be reported as skipped.

The manifests remain project-specific:

- Reaper: reference-language source validation, Python tests, CMake/C17 build and CTest.
- Pytyliki: project-specific C11 architecture and documentation contracts, native CMake build and CTest.
- OPlague: Python inspection tests, Rust formatting/tests/lints and bounded OPL example checks.

## Report contract

The JSON report uses vhs.federation.report.v1. It records per-project status, per-stage command, exit code, elapsed time and a bounded output tail. Exit status is zero only when every selected project passes, or when a dry-run plan is produced.

## Safety and compatibility boundaries

- Commands execute with shell=False; manifests cannot inject shell pipelines or operators.
- Stage working directories cannot escape the selected repository root.
- The runner does not install packages, alter firmware, tune processor settings, load drivers or execute inspected driver payloads.
- OPlague remains a read-only inventory and package-analysis system. Its checks do not certify driver safety or compatibility.
- Passing the matrix proves only the stages declared by the component manifests. It does not claim full Reaper native-backend parity or cross-language ABI equivalence.
- No network fetch or cross-repository clone occurs. Supply trusted local working trees explicitly when they are not sibling directories.

## Extending a component

Add a focused stage to that component's .vhs/toolchain.json, choose a stable stage ID, declare depends_on when required, and keep the command as an argv array. Add tests to the owning project and update this document when the report schema or supported placeholders change.
