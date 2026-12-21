# Reaper Runtime installation and operating model

## Runtime ownership

The Python package is the compatibility reference for the implemented Reaper language surface. It ships the command-line runner, module loader, tree-walk interpreter, verified bytecode VM, diagnostics, resource limits and the developer-facing language services declared in pyproject.toml.

The native C17 compiler/runtime track is a separate, deliberately bounded backend. It must not silently replace the reference runtime: source forms outside its tested lowering subset are rejected rather than being advertised as native-compatible. ELF/DABI64 output, host calls and hardware-facing operations retain their explicit target and capability boundaries.

## Supported host

- Python 3.10 or newer.
- Windows PowerShell, Linux shell or macOS shell.
- A C17 compiler and CMake 3.16+ only when building native targets.

## One-command local installation

From a Reaper source checkout:

**Windows PowerShell**

    Set-ExecutionPolicy -Scope Process Bypass
    .\scripts\install-runtime.ps1

**Linux / macOS**

    bash scripts/install-runtime.sh

Both scripts create an isolated .venv in the checkout (or use the directory in REAPER_VENV), install the Reaper package there, then run the CLI version check, static source check, tree-walk smoke test and VM smoke test. They do not require administrator privileges and do not modify the system Python installation or global PATH.

To activate the environment manually:

- Windows: .\.venv\Scripts\Activate.ps1
- Linux/macOS: source .venv/bin/activate

## Manual installation

    python -m venv .venv
    # Linux/macOS: . .venv/bin/activate
    # Windows PowerShell: .\.venv\Scripts\Activate.ps1
    python -m pip install --upgrade pip setuptools
    python -m pip install --no-deps .
    reaper --version
    reaper --check examples/flow.rpr
    reaper examples/flow.rpr
    reaper --engine vm examples/flow.rpr

For a consumer repository, pin the Reaper source archive to an immutable commit SHA in CI rather than following a floating branch. The exact pin belongs in that consumer workflow and should be updated together with its Reaper source conformance results.

## Install from a versioned runtime release

Version-tagged GitHub Releases publish a universal Python wheel alongside the Reaper Studio desktop archive. After downloading the wheel that matches the release tag, install it into an activated virtual environment:

    python -m pip install --no-deps ./reaper_lang-0.2.0-py3-none-any.whl
    reaper --version
    reaper --check path/to/program.rpr

The wheel is a pure-Python package for the reference runtime, CLI, VM and declared language services. It is not a native machine-code runtime and does not bundle a C compiler, system libraries or privileged host capabilities.
## Build and verify native components

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure

The CMake install step installs the declared native command-line tools, libraries and public headers. This does not expand the native source-language compatibility subset; use the Python reference runtime or bytecode VM for general .rpr programs unless the specific native subset has its own passing conformance fixture.

## Runtime acceptance gates

A release candidate is install-ready only when all of the following pass:

1. The package builds from the source tree and its wheel contains the declared runtime data.
2. reaper --version reports the same version as package metadata.
3. reaper --check accepts the maintained examples.
4. Tree-walk and VM produce matching observable output for the conformance corpus.
5. Module imports, import-cycle rejection, cache isolation and explicit reload=True have regression coverage.
6. The native C17 backend is tested only against the language subset it actually supports.
7. Downstream Reaper consumers pin one immutable runtime revision and execute their own contract fixture in CI.

A successful installer smoke test is not a claim that the entire source language compiles to native machine code.