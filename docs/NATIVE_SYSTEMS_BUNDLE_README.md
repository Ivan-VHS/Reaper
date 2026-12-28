# Reaper Native Systems Toolchain v1 — integration bundle

The source files from the standalone integration bundle are installed in their canonical Reaper locations:

- `reaper/native_systems.py` — bounded host adapter and CLI.
- `selfhost/native_systems_toolchain.rpr` — Reaper-authored facade over the self-hosted native backend.
- `examples/native_systems/` — native build examples.
- `tests/test_native_systems_toolchain.py` — integration tests.
- `docs/NATIVE_SYSTEMS_TOOLCHAIN_V1.md` — feature scope, commands and maturity boundaries.
- `pyproject.toml` — installs the CLI and required Reaper-authored modules.

The backend emits x86-64 System V GNU assembly directly from verified Reaper IR. It does not transpile source into C. A host assembler/linker is still required to produce the ELF executable.

## Install and run

From a clean Reaper checkout:

```sh
python -m pip install -e .
python -m unittest discover -s tests -p "test_native_systems_toolchain.py" -v

# Build a native executable.
reaper-native build examples/native_systems/recursive_sum.rpr -o build/recursive_sum
./build/recursive_sum

# Export assembly without linking.
reaper-native emit-asm examples/native_systems/recursive_sum.rpr -o build/recursive_sum.s
```

Expected executable output:

```text
42
120
```

The bundle is an integration increment, not a replacement copy of the entire Reaper repository. It depends on the existing Reaper self-hosted compiler, execution kernel, VM, runtime and native backend modules, all of which are now included in the package installation manifest.

The supported native executable target is currently Linux x86-64 System V ELF. Unsupported source constructs fail with structured diagnostics rather than falling back to the C17 backend or Python VM.
