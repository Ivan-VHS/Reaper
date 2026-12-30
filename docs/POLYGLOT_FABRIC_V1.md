# VHS Polyglot Fabric v1

**Canonical coordinator:** Reaper  
**Canonical runner:** `.polyglot-fabric/runner.py`  
**Repository contract:** `polyglot.fabric.json`  
**Fleet index:** `.vhs/polyglot-fabric.v1.json`

## Purpose

Polyglot Fabric is a language-neutral execution and supervision layer for the Ivan-VHS repository fleet. It does not combine unrelated languages into one compiler or pretend every recognized file has a working frontend. Each language keeps its own compiler, interpreter, package manager, tests and semantic rules. Fabric joins their independent processes through one inventory, one manifest contract, one concurrent build graph and a unified CI entry point.

Reaper owns the canonical runner and reusable GitHub Actions workflow. Each repository owns its manifest and the actual commands that prove its build and tests. Existing language-specific CI remains authoritative for deeper runtime and platform evidence; Fabric provides a common fleet view and launches declared lanes.

## Three concurrent execution modes

### 1. Independent build graph

`python .polyglot-fabric/runner.py build default --workers 8` executes build steps concurrently when their dependencies are satisfied. `depends_on` defines barriers; a step only starts after all declared prerequisites succeed. A failed prerequisite blocks downstream work while unrelated steps are allowed to finish. Cycles and unresolved dependencies fail closed.

### 2. Mixed-language source blocks

A `.poly` file can hold multiple explicit language blocks:

```text
%% python name=prepare
print("python worker ready")
%% end

%% javascript name=frontend
console.log("javascript worker ready")
%% end
```

`python .polyglot-fabric/runner.py poly example.poly --workers 2` gives each block a temporary source file and invokes its own toolchain in parallel. The default adapter registry covers common runtimes such as Python, JavaScript/TypeScript, C/C++, Rust, Go, Swift, Java, Kotlin, Haskell, Erlang, Elixir, F#, OCaml, Scala, Clojure, Julia, R, Nim, Dart and Zig. A manifest can override or add runtime commands. A listed adapter still requires its compiler/interpreter to be installed; a missing runtime is a real failure, not a fake green status.

### 3. Long-lived service supervision

`python .polyglot-fabric/runner.py run` starts all explicitly declared `services` concurrently, streams their output and terminates the group when stopped or when a service fails. No services start implicitly: a project must opt in by declaring exact command, working directory and environment. This is for application workers and local daemons, not for keeping every compiler busy.

## Repository manifest

Each `polyglot.fabric.json` declares:

- `project`: stable repository identity and description.
- `discovery`: source extensions and explicit language aliases.
- `interoperability`: allowed cross-process contract families and artifact root.
- `runtimes`: custom per-language command or compile/run adapters.
- `build.targets`: DAGs of argv-based commands, dependencies, working directories and timeouts.
- `services`: explicitly opted-in long-lived processes.

Commands are arrays of arguments, not shell strings. Build and service working directories must stay inside the repository root. Timeouts and separate process boundaries keep failures visible and bounded. Credentials should come from GitHub secrets or the runtime environment, never from committed manifests.

## CI and continuous health

The shared reusable workflow is invoked by each repository's own `.github/workflows/polyglot-fabric.yml`. It checks out the calling repository plus the reviewed Reaper runner, validates the local manifest, inventories source languages, executes the selected build target using its parallel DAG, runs a Python/JavaScript concurrent smoke test, and uploads logs and inventory evidence.

The workflow runs on pushes, pull requests, manual dispatch and a six-hour health schedule. This keeps every declared lane continuously represented in CI without pretending that a hosted CI worker is a permanent daemon. Persistent application services should instead be managed by the operating system's service supervisor or a repository-owned runtime manager.

SAM already has an extensive independent polyglot conformance workflow. Fabric calls its fleet-audit manifest as the portfolio-level roll-up and does not create duplicate language builds.

## Interoperability boundary

Different runtimes communicate through versioned JSON, stdin/stdout, local IPC or native FFI only where an explicit contract exists. The C ABI, for example, must have its own ownership, layout, error and conformance tests. A successful build in two languages does not prove their values or memory models are interchangeable.

## Status semantics

| Result | Meaning |
|---|---|
| Passed | All commands in the lane completed successfully. |
| Failed | A command failed, could not start or exceeded its timeout. |
| Blocked | A prerequisite executable or declared dependency is unavailable. |
| Skipped | A declared optional lane was not required for this run. |

A detected source extension is only an inventory observation. Parser, semantic, compiler, runtime and ABI readiness are separate evidence levels. Fabric reports what each repository actually builds instead of upgrading a language's maturity based on its file extension.
