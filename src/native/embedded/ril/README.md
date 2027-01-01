# Reaper Instruction Language (RIL)

**RIL 0.1.0** — experimental low-level language and external code-generation toolchain.

RIL expresses typed machine-oriented operations without exposing physical register allocation. It emits LLVM IR; Clang/LLVM performs target-specific instruction selection, register allocation, object emission and executable generation.

RIL is an opt-in compatibility toolchain, not Reaper's canonical source language and not a replacement for every assembly use case. The existing `native/embedded/asm/` sources remain authoritative for boot, interrupt, privileged and target-specific instruction paths. The existing Reaper compiler pipeline remains canonical for `.rpr`.

See [REAPER_ADOPTION.md](REAPER_ADOPTION.md) for the integration boundary and admission gates.

## Requirements

- Python 3.10+
- LLVM/Clang for native object or executable output
- CMake 3.16+ for the optional C ABI bridge

## Build and test

From the repository root:

```sh
python -m pip install ./native/embedded/ril
python -m unittest discover -s native/embedded/ril/tests -v
cmake -S native/embedded/ril/integration/reaper -B build/reaper-ril-bridge -DREAPER_RIL_BUILD_SMOKE_TEST=ON
cmake --build build/reaper-ril-bridge --parallel
ctest --test-dir build/reaper-ril-bridge --output-on-failure
```
