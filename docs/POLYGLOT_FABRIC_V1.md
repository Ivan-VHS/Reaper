# VHS Polyglot Fabric v1

VHS Polyglot Fabric adds the orchestration layer above the repository's existing native ABIs and language toolchains.

It has three parts:

1. **Language surfaces** — a project manifest records which languages belong to a repository, their real role and maturity, and which interop boundaries are actually present.
2. **Parallel task graph** — independent build, test, lint and package tasks run concurrently. Dependencies determine order; tasks that share undeclared outputs are serialized. A failed task blocks only its dependants, not unrelated branches.
3. **.loom source container** — one text file can contain multiple explicitly tagged source units. The container extracts each unit to its declared path and native extension. Each compiler still parses and compiles its own language.

## Commands

From a Reaper checkout:

~~~sh
python -m reaper.polyglot_fabric plan --root .
python -m reaper.polyglot_fabric run --root . --max-workers 8
python -m reaper.polyglot_fabric extract app.loom ./generated
~~~

The project contract lives at polyglot/project.v1.json. Add tasks to its tasks array:

~~~json
{
  "id": "native-build",
  "language": "c17",
  "argv": ["cmake", "--build", "{workspace}/build/native", "--parallel"],
  "cwd": ".",
  "depends_on": ["native-configure"],
  "outputs": ["build/native"],
  "timeout_seconds": 900
}
~~~

Task fields are explicit: id, declared language, argv, optional relative cwd, depends_on, outputs and timeout_seconds. Commands are argument arrays, never shell strings; common shell -c / -Command forms are rejected. The runner uses shell=False, confines working directories to the selected repository, limits timeouts, validates the DAG and uses declared output paths as concurrency locks.

The argv array is executed as authored after the executable is resolved on PATH. Project tasks are trusted build instructions: review a manifest before running it. The runner does not interpolate shell syntax, install tools, download runtimes, access the network by itself or grant host capabilities.

## Multi-repository fleet

The Reaper distribution includes \`polyglot/fleet.v1.json\`, an allow-listed set of sibling checkout directories. Each checkout contributes only its declared \`polyglot/project.v1.json\` tasks; task IDs are namespaced by repository and output locks are rooted under that repository path.

~~~sh
python -m reaper.polyglot_fabric fleet-plan --workspace-root /work/ivan-vhs
python -m reaper.polyglot_fabric fleet-run --workspace-root /work/ivan-vhs --max-workers 12
~~~

The parent folder should contain the named repository checkouts (for example \`/work/ivan-vhs/Reaper\`, \`/work/ivan-vhs/Pytyliki\`, and so on). Missing or non-Git folders are reported as skipped repositories. The fleet runner does not clone, fetch, pull, merge or modify repository sources.

The project task arrays are intentionally empty until each native build/test command is verified and registered. Therefore the first fleet plan may contain zero runnable tasks; it reports the missing checkouts and the registered language surfaces rather than inventing build commands.

## .loom format

A .loom file begins with #!vhs-loom/1. Each source unit has a JSON header and its own ending marker:

~~~text
#!vhs-loom/1
%%vhs:unit {"id":"native","language":"c11","path":"src/native.c"}
/* C source, compiled by the C toolchain */
%%vhs:end
%%vhs:unit {"id":"host","language":"python","path":"tools/host.py"}
print("Python source, run by the Python host")
%%vhs:end
~~~

The header must have exactly id, language and path. Unit IDs are unique; output paths must be normalized, repository-relative and have an extension registered for the declared language. Nested units, duplicate paths, path traversal, unknown languages, unclosed blocks and oversized containers are rejected. A literal line beginning with a reserved %%vhs: marker is escaped by prefixing it with a backslash.

Extraction does not overwrite existing files unless --overwrite is explicitly supplied. Extracted units remain separate files so language servers, debuggers and compiler diagnostics retain each unit's native language and path.

## Cross-language applications

An application can combine multiple language units when the project declares how they are built and linked:

- Native in-process modules use the repository's already-qualified C ABI or a reviewed C-compatible shim. Exceptions, managed references and language-specific object layouts do not cross that boundary.
- Managed/interpreted runtimes keep their own runtime and communicate through an explicitly declared process or JSON-RPC contract.
- The final link/package task depends on each required language build task and names the actual output artifacts.

A language being listed in a manifest is inventory, not proof that its compiler is installed or its adapter is verified. Missing toolchains are reported as blocked. The task graph is opt-in and on-demand; keeping every interpreter, compiler and application process permanently alive would waste resources and would not make an unsupported language executable.

## Concurrency and safety

- Independent graph nodes are dispatched in parallel up to max_parallel_tasks (1–32).
- Declared dependencies are honored; dependency failure skips downstream work while unrelated tasks continue.
- Tasks that omit output declarations are serialized against all other tasks. Declared equal or nested output paths are also serialized; disjoint sibling outputs may run concurrently.
- Each task has a bounded timeout. argv is passed directly to the executable with no shell.
- Unknown languages, malformed paths, dependency cycles and unavailable executables fail closed.
- The runner does not claim to sandbox in-process native code. Use isolated processes/containers for untrusted code and grant effects through the host's capability policy.
- Existing repository language ownership and ABI v1/v2 contracts remain authoritative. This layer does not invent a universal compiler or merge incompatible language semantics.

## Current maturity

The Reaper implementation contains the .loom parser/extractor, task graph validation, bounded concurrent scheduler and regression tests. Peer repositories receive a common project manifest that describes their language surfaces and existing interop contract. Their own native toolchains remain authoritative; tasks are enabled only when explicitly declared and verified for that project.
