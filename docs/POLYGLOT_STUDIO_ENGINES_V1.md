# VHS Polyglot Studio Engines v1

## Purpose

The engine layer turns Polyglot Studio from a repository dashboard into a multi-tool IDE host. It does not replace native compilers, interpreters, language servers or debug adapters. It starts those tools through explicit argv arrays and speaks their native protocols.

The current implementation has five shared engines:

1. Task Engine — project-aware check/build/run/test plus lint/analyze/format/clean/package/coverage/security/docs/profile/benchmark.
2. LSP Engine — Content-Length JSON-RPC process transport, initialize/shutdown, document lifecycle, completion, hover, definition, references, formatting edits and published diagnostics.
3. DAP Engine — Content-Length DAP transport, initialize, launch, breakpoints, continue/next/step-in/step-out/pause/terminate, threads, stack frames, scopes and variables.
4. Diagnostic Engine — normalizes common GCC/Clang, Rust, Go, Python and MSBuild-style output into stable path/line/column/severity/message records.
5. Project Intelligence Engine — local manifest dependency inventory, project federation map and bounded structural workspace-health scan.

## Unified action surface

The first toolbar has workspace/file navigation, source editing, core tasks and Git. The second toolbar exposes the extended task and protocol actions:

- Package, Coverage, Security, Docs, Profile, Clean.
- Dependencies, Health and Scan Workspace.
- LSP Start/Stop, Completion, Hover, Definition, References, Document Symbols, Workspace Symbols, Code Actions Preview, Rename Preview, Semantic Tokens, Diagnostics and Formatting Preview.
- DAP Connect, Continue, Step, Step In, Step Out, Pause, Stop Debug, Debugger State and Breakpoint.

The command palette exposes the same actions and remains searchable. The bottom panes separate Output, Problems, Git, Search, Dependencies, Diagnostics, Debug and Health. The right-hand Engines panel reports running LSP/DAP sessions separately from tools merely detected on PATH.

## Task Engine

All commands are arrays of process arguments. They are launched with shell=False; shell expressions, command substitution and pipes are not interpreted.

Supported task names:

| Task | Typical native adapter |
|---|---|
| check | Reaper check, Python compileall, Cargo check, Go vet, CMake configure/build |
| build | Cargo, Go, CMake/Make, npm scripts, dotnet, Maven/Gradle, SwiftPM |
| run | Existing language-specific runner or explicit manifest task |
| test | unittest/pytest, Cargo, Go, CTest, npm, dotnet, Maven/Gradle, SwiftPM |
| lint | Ruff, Cargo Clippy, Go vet, Composer validation, RuboCop, luacheck, HLint, sqlfluff |
| analyze | mypy, Clippy, Go vet, TypeScript compiler, clang-tidy and native project checks |
| format | Non-mutating format checks for Ruff, rustfmt, gofmt, Prettier and clang-format |
| clean | Native generated-output cleanup where the project layout is recognized |
| package | Python build, npm pack dry-run, Cargo package listing, Gradle assemble and SwiftPM archive-source |
| coverage | pytest-cov, Go coverage, cargo-llvm-cov and Swift coverage |
| security | pip-audit, npm audit, cargo-audit, govulncheck and Composer audit |
| docs | MkDocs strict build or a project-defined npm docs script |
| profile | Python cProfile or Go benchmark runner |
| benchmark | Go benchmark or Cargo bench |

Not every adapter exists on every machine. An unavailable command stays unavailable. A project can define an exact native task in .vhs-ide.json; the IDE does not invent missing build targets.

Commands that mutate generated outputs or access the network are only executed after the user explicitly chooses the action and confirms the displayed plan. Security audits and package tools may contact external registries or advisory services when the selected native tool does so.

## LSP Engine

The generic LSP client uses stdio Content-Length framing and JSON-RPC request correlation. It initializes a language server, sends document-open/change/close notifications, requests editor services and receives textDocument/publishDiagnostics.

Current generic editor requests are:

- textDocument/completion
- textDocument/hover
- textDocument/definition
- textDocument/references
- textDocument/formatting

Formatting returns WorkspaceEdit/TextEdit data as a preview; it does not silently rewrite the source buffer. Completion/navigation responses are shown in the IDE's Problems/context pane. Published diagnostics are normalized into the Diagnostics pane.

The server's own capability response remains authoritative. A server that does not implement a method may reject that request; the IDE reports the protocol response rather than emulating a result.

## DAP Engine

The generic DAP client also uses stdio Content-Length framing. It initializes and launches a configured adapter, transfers source breakpoints, then exposes continue, next, step-in, step-out, pause and terminate requests. Stack inspection requests threads, stackTrace, scopes and variables when the adapter supports them.

The editor's F9 shortcut toggles a line breakpoint in the local session model. When a DAP adapter is connected, the current source breakpoint set is sent through setBreakpoints. The toolbar and command palette expose the corresponding stepping and inspection controls.

The adapter remains responsible for executable resolution, runtime semantics, breakpoint verification and debuggee lifecycle. The IDE does not claim that every debugger executable found on PATH is itself a stdio DAP adapter.

## Workspace contract

The manifest schema remains vhs.polyglot-workspace.v1. It can combine task commands, language servers, debug adapters and per-language launch options:

~~~json
{
  "schema": "vhs.polyglot-workspace.v1",
  "commands": {
    "check": ["python", "-m", "compileall", "-q", "{workspace}"],
    "build": ["cmake", "--build", "{workspace}/build", "--parallel"],
    "test": ["python", "-m", "unittest", "discover", "-s", "tests", "-v"],
    "lint": ["ruff", "check", "{workspace}"],
    "security": ["pip-audit"]
  },
  "languageServers": {
    "Python": ["pyright-langserver", "--stdio"],
    "Reaper": ["reaper-lsp"]
  },
  "debugAdapters": {
    "Reaper": ["reaper-dap"]
  },
  "debugLaunch": {
    "Reaper": {
      "stopOnEntry": true,
      "program": "{file}",
      "cwd": "{workspace}"
    }
  }
}
~~~

{workspace} and {file} are expanded inside argv values. Custom command definitions must be arrays; shell strings are rejected. The LSP/DAP adapter commands are independent of the task commands. Debug launch objects are passed to the selected adapter, which may ignore unsupported properties.

Known LSP defaults are used only when a compatible executable is found. Python can use Pyright or Pylsp; Reaper uses the repository's LSP. The Reaper DAP service is the only built-in DAP default in this slice. Other DAP adapters must be configured explicitly because debugger executables often need adapter-specific arguments and launch contracts.

## Dependency and health engines

The dependency inventory reads local manifests only:

- package.json dependency groups.
- pyproject.toml project and optional dependency groups.
- requirements.txt.
- Cargo.toml dependency tables.
- go.mod module requirements.
- composer.json.
- Gemfile.lock.
- top-level C# PackageReference entries.

It records repository, manager, package name, version constraint and manifest path. It does not resolve versions, download packages, inspect transitive locks beyond the explicitly parsed records, or contact a registry.

The workspace-health report counts recognized repositories, source/test files, manifests, README files, CI workflow files and TODO/FIXME/XXX markers. These are structural measurements, not a quality score, vulnerability verdict or test result.

## Protocol and process boundaries

- All child processes are started with shell=False.
- Tool detection uses PATH lookups and never executes version probes during startup.
- LSP and DAP processes run with the current user's privileges. Use trusted local adapters.
- No language server or debugger is installed automatically.
- Protocol frames are bounded; a single message may not exceed 16 MB.
- Protocol stdout is reserved for framed JSON. Adapter diagnostics are retained separately from protocol responses.
- Untrusted source execution, build commands, formatting changes and network Git actions require explicit UI interaction.
- The IDE does not store credentials or bypass repository protections.

## Current maturity and remaining work

| Capability | Status |
|---|---|
| Dense multi-row toolbar, searchable palette and eight bottom panes | Implemented |
| Shared task execution and native project task planning | Implemented for recognized layouts plus custom manifest |
| Generic LSP process transport and common editor requests | Implemented; actual language support depends on installed server |
| LSP diagnostics collection | Implemented |
| Generic DAP process transport and stepping/inspection requests | Implemented; adapters other than Reaper require explicit configuration |
| Breakpoint model and DAP setBreakpoints | Implemented |
| Common compiler-output diagnostic parsing | Implemented for common formats |
| Local dependency inventory and health facts | Implemented for listed manifests |
| Semantic refactoring and apply-workspace-edit workflow | Not yet implemented |
| Full semantic token highlighting across all languages | Not yet implemented |
| Multiple simultaneous DAP targets and multi-process sessions | Not yet implemented |
| Automatic package resolution, installation, workspace migration and cross-repository merging | Not implemented |

A profile or adapter is not marked as semantically complete merely because its file extension is recognized or its executable exists.

## Verification

Run both focused test modules:

~~~sh
python -m unittest tests.test_polyglot_studio tests.test_polyglot_engines -v
~~~

Then run the full repository gate:

~~~sh
make verify-all
~~~

The engine test suite exercises fake stdio LSP/DAP servers, request correlation, multiple open documents, asynchronous diagnostics, symbols/code actions/rename/semantic-token requests, DAP configuration completion, native diagnostic parsing, local dependency manifest inspection and task-plan contracts.
