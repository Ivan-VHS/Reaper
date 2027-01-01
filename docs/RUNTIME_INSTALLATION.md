# Reaper Runtime installation and operating model

## Product contract

Reaper (`.rpr`) is the canonical language, semantic authority and target application runtime for the Ivan-VHS portfolio. The supported public interface is the Reaper command family (`reaper`, `reaper-studio`, and versioned native target tools), not a language-host invocation.

The native C17 compiler/runtime is a deliberately bounded execution backend. It must reject source forms outside its verified lowering subset rather than silently claim full language support. DABI64/ELF, host calls and hardware-facing operations retain explicit target and capability boundaries.

## Native toolchain bring-up

The native subset can be configured and tested with Git, CMake 3.16+ and a C17-capable compiler:

```sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release -DREAPER_BUILD_TESTS=ON
cmake --build build/native --parallel
ctest --test-dir build/native --output-on-failure
./build/native/reaper-c --eval "1 + 2 * 3"
./build/native/reaper-c --run examples/native_expression.rpr
```

These commands verify only the native language slice documented by its conformance fixtures. They are not proof that the complete Reaper compiler, Studio, LSP, DAP, package manager or full language runtime is self-hosted.

## Reaper command interface

When a Reaper CLI distribution is available, use the stable command interface:

```sh
reaper --version
reaper --check examples/flow.rpr
reaper examples/flow.rpr
reaper --engine vm examples/flow.rpr
reaper-studio
```

For a consumer repository, pin the Reaper source archive or binary distribution to an immutable commit/release identifier and run the consumer's own Reaper contract fixtures in CI. Never follow a floating branch for production builds.

## Transitional compatibility host

The complete language and several developer-facing services still have compatibility-host dependencies. The current compatibility implementation includes legacy Python-based components and packaging metadata. This is migration-only infrastructure; it is not the target runtime, must not be advertised as the product's runtime language, and must not become a new production dependency for consuming repositories.

Do not remove that compatibility code until the matching Reaper-native implementation has passed:
- positive, negative, malformed-input, boundary and recovery fixtures;
- tree-walk/VM/native observable-behavior parity for the declared feature set;
- clean build, install and test with Python absent;
- deterministic stage-to-stage self-host bootstrap;
- native CLI, package, formatter, test-runner, LSP, DAP and Studio acceptance gates.

The existence of a Reaper source file, a C ABI, an installer script or a green compatibility-host test does not satisfy these gates.

## Runtime acceptance gates

A release candidate is install-ready only when all of the following pass:

1. The native Reaper compiler/runtime builds from a clean checkout.
2. The public `reaper` command reports a version tied to the same source/release revision.
3. `reaper --check` accepts maintained source examples.
4. The declared execution backends produce matching observable results for their shared conformance corpus.
5. Module imports, import-cycle rejection, cache isolation and explicit reload behavior have regression coverage.
6. The native backend is tested only against the language subset it actually supports.
7. Build, test, package, documentation, Studio, language services and release workflows complete without Python.
8. Downstream consumers pin one immutable Reaper revision and execute their own contract fixture.

A successful native-subset smoke test is not a claim that the complete source language is already self-hosted or compiled to native machine code.
