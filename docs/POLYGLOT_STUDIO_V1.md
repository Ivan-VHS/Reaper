# VHS Polyglot Studio v1

## Purpose

VHS Polyglot Studio is a single local-first IDE shell for the Ivan-VHS repository fleet. It consolidates project navigation, source editing, native task execution, toolchain discovery and Git operations without flattening independent repositories into one artificial source tree.

The editor is language-neutral. Each project keeps its own compiler, runtime, dependency graph, build system, test runner, license and release process. Shared workflows are adapters around those native contracts, not replacements for them.

## First implementation slice

The **reaper-polyglot-studio** command starts a dense desktop workspace with:

- A tabbed source editor, file explorer, bounded text search and new/open/save/save-all actions.
- A repository-federation panel for the ten configured Ivan-VHS repositories.
- Optional clone-all, clone-selected and fetch-only fleet synchronization.
- A local toolchain inventory covering compilers, runtimes, build systems, LSP servers and debugger adapters.
- Explicit check, build, run and test task planning for common project layouts.
- A custom task contract for projects whose build system is not yet recognized.
- Git status, diff, branch/log inspection, single-file staging, staged-only commits, fetch, fast-forward-only pull and push.
- Formatter discovery for common source languages.
- A searchable command palette and a language/toolchain matrix.
- A debug-bridge availability panel.

The initial registry includes 30 language and project profiles: Reaper, Python, C, C++, C#, JavaScript, TypeScript, Rust, Go, Java, Kotlin, Swift, PHP, Ruby, Lua, Zig, Haskell, Erlang, Elixir, SQL, Bash, PowerShell, Assembly, HTML, CSS, JSON, YAML, Markdown, Dockerfile and Malbolge. This is an extensible initial profile set, not a claim that every language identified by GitHub Linguist has a dedicated compiler/debugger integration.

## Repository federation

| Repository | Canonical responsibility | Initial language surfaces |
|---|---|---|
| Reaper | Language semantics, compiler pipeline, LSP/DAP and Studio | Reaper, Python, C17 |
| Pytyliki | Processor diagnostics and bounded measurement | C, Python, optional Rust |
| OPlague | Read-only hardware and driver-package inspection | Python, Rust, Slint |
| VentuSample | Deterministic audio generation and DSP | C, C++, Python |
| DAK | Duck platform foundations and desktop surfaces | C, C++, Python, JavaScript, HTML, CSS |
| Kaskad | K3 research and exact computational tools | Python, C, HTML, CSS |
| SAM | Polyglot policy and safe auto-merge control plane | C#, TypeScript, Go, Rust, Kotlin, Swift, PHP, SQL, Bash, Lua, Zig, Haskell, Erlang, Reaper |
| Kungen | Karate-dō curriculum and editorial knowledge base | Markdown, JSON, HTML, CSS, Python |
| Potreby | Game runtime, combat systems and gameplay integration | C++, C, Python, C#, Reaper |
| DIND | Reaper-native animation, video, compositing and render studio | Reaper, Python tooling |

The fleet list is an index of peer projects. It does not authorize the IDE to move files between repositories, overwrite their manifests, infer licenses, or silently merge their implementations.

## Launch

Install the Reaper package from the repository root:

~~~sh
python -m pip install -e .
~~~

Launch the IDE:

~~~sh
reaper-polyglot-studio
~~~

Or pass the parent directory containing local checkouts:

~~~sh
reaper-polyglot-studio /path/to/ivan-vhs-workspace
~~~

The desktop surface uses Python's Tk interface. Tkinter must be available in the selected Python distribution.

## Project task contract

A project may declare native task commands in **.vhs-ide.json**:

~~~json
{
  "schema": "vhs.polyglot-workspace.v1",
  "commands": {
    "check": ["python", "-m", "compileall", "-q", "{workspace}"],
    "build": ["cmake", "--build", "{workspace}/build", "--parallel"],
    "run": ["python", "{file}"],
    "test": ["python", "-m", "unittest", "discover", "-s", "tests", "-v"]
  }
}
~~~

Supported task names are **check**, **build**, **run** and **test**. Each command is an argv array; **{workspace}** and **{file}** are expanded to resolved local paths. The IDE starts commands with **shell=False**. It does not evaluate shell pipelines, redirects or interpolated command strings.

If a task is not configured and no safe native project convention is recognized, the action remains unavailable rather than guessing a command. SQL files are not executed against an implicit database. Custom commands are trusted project code: review their contents before running them.

## Common workflow

1. Open a parent workspace containing several cloned repositories, or open one repository directly.
2. Use the Fleet tab to inspect repository responsibilities and language surfaces.
3. Clone the selected repository or the configured fleet when the local checkout is missing.
4. Open a source file, edit it and save it.
5. Run Check, Build, Run or Test. The IDE shows the planned argv and requires confirmation before execution.
6. Inspect output, problems, search matches and Git state in the bottom panel.
7. Stage only the current file when appropriate, review the Git diff, then commit already-staged content.
8. Fetch, pull or push only after confirming the explicit network action.

## Safety and data boundaries

- Toolchain discovery performs PATH lookup only. It does not run version commands or execute discovered tools during startup.
- The editor reads and writes UTF-8 text files within the selected workspace and enforces a bounded file size.
- Path resolution rejects traversal and symlink targets that leave the selected workspace.
- Generated folders such as .git, node_modules, build, dist and target are excluded from the explorer and search.
- Build, test, run and formatting actions require a confirmation dialog.
- Git commands use argv arrays and shell=False. The IDE never force-pushes, rewrites history, stages every file implicitly, disables branch protection or bypasses review.
- Commit applies only to content already staged by the user. The Stage action targets one selected file.
- Fleet synchronization fetches remote refs only; it does not pull, merge or modify the working tree.
- The IDE does not store GitHub credentials. Clone/fetch/pull/push use the user's local Git credential configuration.
- A detected compiler or language server is not proof that the project is configured or that the tool supports every feature of the language.

## Engine integration and current maturity

The expanded v0.2 engine layer is specified in [POLYGLOT_STUDIO_ENGINES_V1.md](POLYGLOT_STUDIO_ENGINES_V1.md).

| Capability | v0.2 status |
|---|---|
| Dense two-row toolbar, searchable command palette and nine bottom panes | Implemented |
| Ten-repository fleet index, clone-selected/all and fetch-only fleet sync | Implemented |
| PATH-only toolchain discovery across compilers, runtimes, formatters, LSP and DAP tools | Implemented |
| check/build/run/test plus lint/analyze/format/clean/package/coverage/security/docs/profile/benchmark task planning | Implemented for recognized ecosystems plus custom argv tasks |
| Git status/diff/log/branch, selected-file staging, staged-only commits, fetch, FF-only pull and push | Implemented |
| Fleet Check/Build/Test plans with per-repository native task runners and Fleet Git Status | Implemented for cloned repositories with recognized contracts; unsupported projects are reported as skipped |
| Project-scoped multi-document LSP, live changes, completion, hover, definition, references, symbols, code actions, rename, semantic tokens, formatting preview and live diagnostics | Implemented as protocol requests/previews; actual methods depend on server capability |
| DAP stdio transport, project launch config, breakpoints before configurationDone, continue/step/pause/terminate, thread/stack/scope/variable inspection | Implemented; Reaper is the built-in default, other adapters require explicit configuration |
| Compiler diagnostic normalization for common GCC/Clang, Rust, Go, Python and MSBuild output | Implemented |
| Local npm/PyPI/Cargo/Go/Composer/Bundler/NuGet dependency manifest inventory | Implemented; no registry access or dependency resolution |
| Structural workspace health and project federation map | Implemented |
| Full semantic highlighting and cross-language semantic refactoring | Not yet implemented |
| Apply LSP workspace edits directly into dirty editor buffers | Not yet implemented; formatting is preview-only |
| Multiple simultaneous DAP targets and multi-process debug sessions | Not yet implemented |
| Unified cross-ecosystem package solver or automatic dependency installation | Not implemented |
| Cross-repository source migration, automatic source merging or shared build output tree | Not implemented |

The LSP/DAP transport is real protocol code, not an availability badge. The expanded command banks are arranged into compact grids so the additional controls remain visible instead of overflowing a single row. An adapter is usable only when its executable is installed and its advertised capabilities match the requested operation. The Reaper language service remains the reference LSP for Reaper source; other languages use installed/configured native servers. LSP sessions are isolated by project root and can manage multiple open documents.

## Workspace and adapter manifest

The same vhs.polyglot-workspace.v1 manifest can hold custom task argv arrays, languageServers, debugAdapters and per-language debugLaunch objects. See [POLYGLOT_STUDIO_ENGINES_V1.md](POLYGLOT_STUDIO_ENGINES_V1.md) for a complete example. All commands use argv arrays and shell=False; shell strings are rejected.

## Verification

Run the focused contract tests:

~~~sh
python -m unittest tests.test_polyglot_studio tests.test_polyglot_engines -v
~~~

Run the repository verification suite:

~~~sh
make verify-all
~~~

The engine tests exercise fake stdio LSP/DAP servers, request correlation, diagnostics parsing, task planning, workspace confinement, local dependency inventory and toolchain contracts.
