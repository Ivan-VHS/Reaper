# RIL adoption boundary in Reaper

**Module:** `native/embedded/ril/`  
**Version:** RIL 0.1.0  
**Status:** experimental, separately built, host-tested external toolchain  
**Primary repository workstream:** Language Engineering  
**Execution mode:** explicit external-process invocation only

## Placement and purpose

RIL is stored beside `native/embedded/asm/` as an optional, architecture-neutral way to describe a bounded set of low-level operations without writing register allocation or instruction-selection code by hand. The source package retains its parser, validator, examples and tests.

The current implementation is a compatibility/bootstrap toolchain, not a new canonical Reaper language track. Its frontend is Python 3.10+; it emits LLVM IR; Clang/LLVM performs target-specific instruction selection, register allocation, object emission and executable generation. Its C bridge invokes the CLI as a separate child process and does not embed the Python runtime.

## What is verified

- RIL parser and validator tests pass with the package's unittest suite.
- The CLI builds and executes the included native example on a supported host.
- The C ABI bridge builds as a standalone C17 static library.
- The C bridge's malformed-argument contracts and CLI invocation are exercised by the dedicated integration CTest suite.
- A dedicated GitHub Actions workflow checks the package and bridge when these paths change.

These checks are host evidence. They do not establish cross-target ABI parity, freestanding output, deterministic object bytes, kernel suitability or physical hardware execution.

## Explicit non-goals of 0.1.0

- No `.rpr` source parser or Reaper Typed AST/HIR/MIR adapter.
- No mapping to Reaper's canonical source spans, diagnostic registry or LSP.
- No registration in the default Reaper build graph or root CMake build.
- No direct Reaper machine-code encoder or independent object/linker backend; the LLVM/Clang toolchain is required for native output.
- No privileged instructions, boot sectors, interrupt entry/exit, MMIO, firmware, linker scripts, inline assembly, SIMD intrinsic surface or device access contract.
- No claim that RIL replaces every use of assembly in Reaper.

`native/embedded/asm/` remains authoritative for target-specific bridge leaves, boot/interrupt work and instructions that RIL 0.1 cannot represent. The existing Reaper-native compiler pipeline remains canonical for `.rpr` source.

## Build and test

```sh
python -m pip install ./native/embedded/ril
python -m unittest discover -s native/embedded/ril/tests -v
cmake -S native/embedded/ril/integration/reaper -B build/reaper-ril-bridge -DREAPER_RIL_BUILD_SMOKE_TEST=ON
cmake --build build/reaper-ril-bridge --parallel
ctest --test-dir build/reaper-ril-bridge --output-on-failure
```

Clang is required for native `.o`/executable output. The bridge smoke test expects the installed `rilc` command to be available on `PATH`.

## Admission gates before deeper integration

1. Define a versioned, lossless Reaper typed-IR subset that can lower to RIL; do not translate `.rpr` source text directly or bypass the canonical verifier.
2. Preserve type widths, signedness, overflow semantics, memory effects, calling convention, alignment, source spans and deterministic diagnostics.
3. Add target profiles and positive/negative conformance fixtures for each supported object format and ABI. Unsupported operations must fail closed.
4. Add a supervised compiler invocation with explicit executable identity, environment, timeout, resource limits, output paths and provenance checks.
5. Map toolchain diagnostics into stable Reaper diagnostic codes and editor source maps without dropping original locations.
6. Demonstrate behavior parity against the existing Reaper native backend before considering any migration of current `.rpr` or assembly paths.
7. Only then consider enabling the module in the default toolchain registry or root build. Until those gates pass, keep it opt-in and external-process-only.

Importing this source tree never executes it. Only an explicit build/test action with a locally installed, reviewed toolchain may run the compiler.
