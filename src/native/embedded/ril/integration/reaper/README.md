# Reaper integration adapter

This adapter connects RIL to Reaper's host-side build and native toolchain layers without making Reaper depend on the compiler's Python modules.

## Python host integration

Install RIL into the same Python environment used by Reaper:

```bash
python -m pip install /path/to/reaper-ril
```

Then import the adapter:

```python
from ril_toolchain import RILToolchain

toolchain = RILToolchain()
checked = toolchain.check("src/kernel_math.ril")
if not checked.ok:
    raise RuntimeError(checked.stderr or checked.stdout)

built = toolchain.build("src/kernel_math.ril", "build/kernel_math.o", emit="obj")
if not built.ok:
    raise RuntimeError(built.stderr or built.stdout)
```

The adapter uses argument arrays and never invokes a shell. Add the resulting object to an explicitly selected native link step.

## C host integration

```bash
cmake -S integration/reaper -B build/reaper-ril-bridge -DREAPER_RIL_BUILD_SMOKE_TEST=ON
cmake --build build/reaper-ril-bridge --config Release
ctest --test-dir build/reaper-ril-bridge --output-on-failure
```

The C ABI bridge runs the CLI as a child process; it does not embed Python or expose compiler internals. The end-to-end smoke test requires the installed `rilc` command on `PATH`.

## Integration boundary

This is an external-process adapter, not an in-process compiler API. It does not parse `.rpr`, lower Reaper Typed IR, register diagnostics/LSP support, or add RIL to Reaper's default build graph. Those steps require the admission gates described in [REAPER_ADOPTION.md](../REAPER_ADOPTION.md).
