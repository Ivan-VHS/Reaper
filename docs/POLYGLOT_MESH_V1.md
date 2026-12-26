# VHS Polyglot Mesh v1

**Purpose:** one always-available coordinator for independent language toolchains distributed across the Ivan-VHS repositories.

## What stays online

The coordinator is a long-lived, loopback-only service. It keeps a registry of the language toolchains discovered on the host, probes their availability periodically, accepts task requests and schedules declared work concurrently. Compilers and interpreters remain separate native processes and are started only for a requested task; they are not kept idle merely to appear online.

This distinction matters: the service can remain online continuously, while each compiler/runtime is invoked when work exists. A missing toolchain is reported as \`offline\`, never as a successful or simulated runtime. A persistent service requires an always-on computer or server and an OS service manager; GitHub Actions are finite CI jobs and are not the always-on host.

## Repository layout

Every repository carries two manifests:

- \`.vhs/polyglot-mesh.peer.v1.json\` — language/toolchain identities, probe commands, bounded concurrency and smoke tasks for that repository.
- \`.vhs/polyglot-mesh.v1.json\` — settings for running a coordinator against that repository's local peer manifest.

The Reaper repository also carries \`.vhs/polyglot-mesh.workspace.v1.json\`, which joins all ten peer manifests when the repositories are checked out as sibling directories. If the repositories live elsewhere, pass their peer manifests with repeated \`--peer\` arguments.

Reaper owns the coordinator implementation and versioned control protocol. Each project retains its own source language, build system, compiler, dependency graph and release process. The mesh does not merge grammars or translate every language into Reaper.

## Install and run

From the Reaper checkout, install the Reaper Python package and make sure the desired toolchains are installed and present on \`PATH\`:

\`\`\`sh
python -m pip install -e .
python -m reaper.polyglot_mesh --manifest .vhs/polyglot-mesh.workspace.v1.json probe
python -m reaper.polyglot_mesh --manifest .vhs/polyglot-mesh.workspace.v1.json smoke
python -m reaper.polyglot_mesh --manifest .vhs/polyglot-mesh.workspace.v1.json serve
\`\`\`

When the repositories are not siblings, add each peer manifest:

\`\`\`sh
python -m reaper.polyglot_mesh --manifest .vhs/polyglot-mesh.v1.json \\
  --peer ../Pytyliki/.vhs/polyglot-mesh.peer.v1.json \\
  --peer ../DAK/.vhs/polyglot-mesh.peer.v1.json serve
\`\`\`

The coordinator binds only to \`127.0.0.1\` by default and rejects a non-loopback bind in v1. For local-host hardening, set a high-entropy \`VHS_POLYGLOT_MESH_TOKEN\`; when present, every JSONL request must include the same \`token\` field. Do not publish this local control port to the network.

\`probe\` reports which toolchains are actually available. \`smoke\` invokes each online peer's declared \`smoke\` task; offline runtimes remain visible in the aggregate report. A smoke pass proves only that the declared sample program ran on that host and toolchain version, not that every source file or language feature in a repository is supported.

## Control protocol

The service accepts one UTF-8 JSON object per line over TCP loopback and replies with one JSON object per line. Supported operations:

\`\`\`json
{"op":"health"}
{"op":"runtimes"}
{"op":"probe_all"}
{"op":"probe","runtime":"reaper/python"}
{"op":"run","runtime":"reaper/python","task":"smoke"}
{"op":"run_all","task":"smoke"}
\`\`\`

A configured token is supplied as \`{"op":"health","token":"..."}\`. Requests and output are bounded. Task commands are argument arrays, not shell strings. The supervisor uses per-runtime and global concurrency limits, a bounded pending queue, per-task wall-time ceilings, capped output, temporary source files, and process-group termination on POSIX timeout. A child is never granted more authority than the host process already has; this is a process supervisor, not a replacement for OS isolation. Do not register untrusted tasks or manifests.

## Service-manager example

A sample systemd unit is provided at \`deploy/systemd/vhs-polyglot-mesh.service\`. Create a dedicated `vhsmesh` account/group with read access to the Reaper checkout and all sibling repository checkouts, adapt the manifest and working-directory paths for the target host, install the unit, then enable it with the host service manager. On Windows, register the same command through Task Scheduler or a service wrapper configured to restart on failure.

## Safety and compatibility boundaries

- No shell is invoked; all commands are argv arrays.
- Only peer-manifest-declared commands and temporary files are used.
- Peer working directories and temporary file names are confined to their roots.
- The control server is loopback-only in v1; optional token checking uses \`VHS_POLYGLOT_MESH_TOKEN\`.
- Every task has a timeout. Process groups are terminated on POSIX timeout and the process is reaped.
- Concurrency and pending work are bounded globally and per runtime.
- A runtime is \`online\` only after an actual configured version probe succeeds; no capability is inferred from an extension or catalogue entry.
- Unsupported transports, language features, targets or absent toolchains remain unavailable instead of being silently emulated.

## Verification

Run the focused suite and static compilation:

\`\`\`sh
python -m unittest discover -s tests -p 'test_polyglot_mesh.py' -v
python -m py_compile reaper/polyglot_mesh.py tests/test_polyglot_mesh.py
\`\`\`

The CI workflow runs the same test suite on a clean runner. Runtime availability on a developer host is a separate observation captured by \`probe\` and \`smoke\`.
