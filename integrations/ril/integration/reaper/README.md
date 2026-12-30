# Reaper integration adapter

The adapter in this folder is intended to connect RIL to Reaper's existing build and native toolchain layers without making Reaper depend on the compiler's Python modules.

## Python host integration

Install RIL into the same Python environment used by Reaper:

```bash
python -m pip install /path/to/reaper-ril
```

Then import the adapter:

```python
from ril_toolchain import RILToolchain

toolchain = RILToolchain()  # resolves `rilc` from PATH
checked = toolchain.check("src/kernel_math.ril")
if not checked.ok:
    raise RuntimeError(checked.stderr or checked.stdout)

built = toolchain.build("src/kernel_math.ril", "build/kernel_math.o", emit="obj")
if not built.ok:
    raise RuntimeError(built.stderr or built.stdout)
```

The adapter uses argument arrays and never invokes a shell. Add the resulting `.o`/`.obj` to Reaper's existing native link step.

## C host integration

Build the static bridge:

```bash
cmake -S integration/reaper -B build/reaper-ril-bridge
cmake --build build/reaper-ril-bridge --config Release
```

Link `reaper_ril_bridge` into the Reaper host-side build service. Set the path to the installed `rilc` executable and call `reaper_ril_check` or `reaper_ril_build`. The compiler's detailed diagnostics are written to the host process stderr; the bridge returns an exit code and a short status string.

Example C call:

```c
#include "reaper_ril_bridge.h"

char diagnostic[256];
int status = reaper_ril_build(
    "rilc", "src/kernel_math.ril", "build/kernel_math.o", "obj",
    "x86_64-unknown-linux-gnu", "native", diagnostic, sizeof diagnostic);
if (status != 0) {
    /* Route diagnostic into Reaper's existing build error registry. */
}
```

## Final host-side wiring still required

The real Reaper source tree and its compiler/LSP/build registration APIs were not present in this task. The adapter is therefore buildable and callable, but these host-specific steps remain:

1. register `.ril` as a source file kind;
2. add RIL outputs to the native link graph;
3. map stderr/compiler exit status to Reaper's stable diagnostic code registry;
4. add editor syntax/LSP support and incremental build cache keys;
5. add cross-platform CI jobs against Reaper's actual supported targets.

Do not load untrusted `.ril` as a privileged kernel module. Compile and link it under the same trust and review policy as native C/C++ modules.
