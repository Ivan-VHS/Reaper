# Reaper compiler source distribution

This is a reproducible source snapshot of the complete tracked Reaper checkout: reference runtime, compiler frontends, Reaper-authored compiler sources, native compiler components, headers, examples, tests, standard library and build metadata.

It is a **source archive**, not a prebuilt executable. The current main CLI uses the Python reference host; the hosted native AOT route requires an installed C17 compiler. The project's self-hosted bootstrap and universal native backend are not certified complete.

## Requirements

- Python 3.10 or newer.
- GCC- or Clang-compatible C17 compiler for hosted native builds.
- CMake 3.16+ only for the native CMake component/test targets.

## Install

Extract the ZIP and open a terminal in the extracted \`Reaper\` directory:

\`\`\`sh
python -m venv .venv
# Linux/macOS
. .venv/bin/activate
# Windows PowerShell: .venv\\Scripts\\Activate.ps1

python -m pip install --upgrade pip setuptools wheel
python -m pip install -e .
python -m reaper --version
\`\`\`

## Check, run and compile

\`\`\`sh
# Parse and statically check without executing
python -m reaper --check examples/flow.rpr

# Run with the reference runtime
python -m reaper examples/flow.rpr

# Emit verified portable Quarry IR
python -m reaper.compiler_cli examples/advanced/calculation_flow.rpr --optimize

# Build the documented hosted native AOT subset
python -m reaper build examples/native_target_runtime_smoke.rpr --output build/native-smoke
./build/native-smoke

# Reaper-authored CFG pipeline: C17 output or hosted executable
reaper compile examples/native_target_runtime_smoke.rpr --emit-c build/native-smoke.c
reaper compile examples/native_target_runtime_smoke.rpr --native build/native-smoke
\`\`\`

On Windows use \`build/native-smoke.exe\` and invoke it in PowerShell.

## Capability boundaries

| Entry point | Provides | Does not establish |
|---|---|---|
| \`python -m reaper\` | Reference execution semantics and CLI | Native backend parity |
| \`python -m reaper.compiler_cli\` | Checked frontend and deterministic Quarry IR | Native machine-code generation |
| \`reaper build\` | Checked, bounded source subset to host executable through C17 | Full \`.rpr\` language support or a Reaper-written machine-code backend |
| \`reaper compile\` | Reaper-authored CFG pipeline and checked C17 emission for its documented subset | Full language parity, DABI64 executable or Python-free bootstrap |
| \`selfhost/x86_64_codegen.rpr\` and ELF/DABI64 components | Experimental or narrowly qualified native code-generation slices | General linker, loader, runtime or complete self-hosting |

A feature accepted by the reference runtime is not automatically supported by every native backend. Unsupported constructs must fail with diagnostics. See \`docs/NATIVE_COMPILER.md\`, \`docs/SELFHOST_COMPILER_CLI_V1.md\`, \`docs/COMPILER_PIPELINE_V1.md\` and \`docs/REAPER_SELF_CONTAINED_TOOLCHAIN_V1.md\` for exact stage contracts.

## Verify and reproduce

\`\`\`sh
python -m unittest discover -s tests -p "test_compiler_distribution.py"
python -m unittest discover -s tests -p "test_selfhost_compiler_cli.py"
python -m unittest discover -s tests -p "test_selfhost_c17_codegen.py"
python -m unittest discover -s tests -p "test_native_compiler.py"
python -m unittest discover -s tests -p "test_native_cli.py"
\`\`\`

The archive manifest stores the source commit, included file paths, file sizes and individual SHA-256 hashes. A sibling \`.sha256\` file verifies the ZIP. The packager fixes ZIP metadata and entry order so repeated builds of the same checkout are byte-identical.
