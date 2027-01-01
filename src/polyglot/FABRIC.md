# VHS Polyglot Fabric

Polyglot Fabric coordinates mixed-language applications without replacing each repository's native build system or canonical language.

## Included capabilities

- Extracts individual language cells from one `.poly` source container into ordinary source files under `build/polyglot/generated/`.
- Builds independent modules concurrently, respecting declared `build_depends_on` edges.
- Starts all declared runtime modules concurrently and prefixes their output with module IDs.
- Exposes declared dependency artifact paths as `POLYGLOT_DEP_<MODULE_ID>_OUTPUT`.
- Runs argument arrays directly; no implicit shell expansion is used.

It does **not** keep every compiler permanently running. Toolchains are invoked concurrently when a build or run is requested. Only modules registered in `fabric.json` participate.

## Mixed-language source format

```text
%%polyglot 1
%%module id=native_math language=c11 path=native/math.c
/* C11 source */
%%endmodule

%%module id=python_host language=python path=host/app.py
# Python source
%%endmodule
```

Each cell has a unique ID, a language ID and a safe relative output path. The file is a container: its blocks are extracted and passed to their normal compiler or runtime.

## Commands

```sh
python polyglot/fabric.py validate
python polyglot/fabric.py list
python polyglot/fabric.py build
python polyglot/fabric.py run
python polyglot/fabric.py self-test
```

Run `build` before `run`. The manifest is `polyglot/fabric.json`.

A module declares `id`, `language`, `source` (a path or `file.poly#cell_id`), optional `output`, and one or more `build` / `run` argv arrays. Optional fields are `sources`, `build_depends_on`, `run_depends_on`, and `env`. Commands support `{root}`, `{build}`, `{source}`, standalone `{sources}`, `{output}`, `{module}`, `{language}`, and `{dep:module_id}`. Multiple commands within one module are sequential; separate modules are parallel.

The included example compiles a C11 shared library from one cell and runs a Python host from another cell in the **same file**. Python calls the native function through `ctypes`. For in-process native interop use a versioned C ABI; for runtimes that cannot share an ABI use IPC/RPC or WebAssembly/WASI. A language identifier is not proof that its compiler is installed.

Only execute trusted manifests: build and run commands are executable repository configuration. This tool is an orchestrator, not a sandbox or capability broker. Existing ABI, privilege, memory-ownership and platform policies remain authoritative.
