# Reaper stage gates and native module linking v1

**Status:** implementation support for deterministic verification and module-link admission. This document does not claim that Stage2/Stage3 or a Python-free Reaper seed already exist.

## Stage2/Stage3 C17 parity

The C17 executable `reaper-bootstrap-evidence` compares two files byte-for-byte, reports the first differing byte, and computes SHA-256 for both inputs:

```sh
reaper-bootstrap-evidence compare-c17 build/stage2/reaper-compiler.c build/stage3/reaper-compiler.c
```

Exit codes: 0 means byte-identical; 1 means mismatch; 2 means an input or I/O error. A successful comparison is the required evidence for the generated-C parity gate, not merely equal program output.

## Seed verification

```sh
reaper-bootstrap-evidence verify-seed dist/reaper-seed EXPECTED_SHA256
reaper-bootstrap-evidence sha256 dist/reaper-seed
```

The expected digest must come from a separately reviewed seed manifest. Hashing a binary without an independently pinned expected digest is not seed verification. No Reaper self-host seed binary is published by this increment.

## Compiler corpus

`selfhost/compiler_stage_corpus.rpr` defines the current Stage0 corpus for arithmetic, control flow, direct functions, fixed arrays, indexing, `each`, native C17 output, and stable negative diagnostics. It runs under the current reference host and is included in the Reaper-native test manifest. It is not yet a full repository corpus and has not been executed by an independent Stage2 binary.

## Native module-link plan

`selfhost/module_link_plan.rpr` validates versioned source identities, dependency acyclicity, export uniqueness, import-provider relationships, canonical lowercase SHA-256 digest *format* and stable topological ordering. It does not read or hash the source files itself, and therefore does not prove that a manifest digest matches file contents; a native build orchestrator must perform that check before admitting the plan. It produces `reaper.native-module-link-plan.v1`. This is an admission/link-plan contract only: the current selfhost C17 emitter still does not emit independent object files with cross-module relocations or resolve those symbols into one executable.

The repository's separate ELF64 linker is an existing lower-level component; it is not yet connected to the Reaper-authored `compiler.rpr` source-module pipeline.

## Optional CMake evidence gates

When actual independently generated outputs exist, configure and run the exact-byte comparison target:

```sh
cmake -S . -B build/stage-parity \
  -DREAPER_BOOTSTRAP_STAGE2_C17=/absolute/path/to/stage2/compiler.c \
  -DREAPER_BOOTSTRAP_STAGE3_C17=/absolute/path/to/stage3/compiler.c
cmake --build build/stage-parity --target reaper-verify-stage2-stage3-parity
```

When a seed executable is available and its expected digest has been pinned independently:

```sh
cmake -S . -B build/seed-check \
  -DREAPER_BOOTSTRAP_SEED=/absolute/path/to/reaper-seed \
  -DREAPER_BOOTSTRAP_SEED_SHA256=lowercase-64-character-sha256
cmake --build build/seed-check --target reaper-verify-bootstrap-seed
```

These targets are intentionally conditional. They do not manufacture stage outputs or hashes, and no seed is available in the current branch.
 
## Current self-hosting blockers

The native vertical slice is not yet sufficient to compile `selfhost/compiler.rpr` itself. A source inventory of that file on this branch finds **15 nested `craft` declarations**. Several are local helpers over mutable compiler state (instruction lists, bindings, CFG blocks, slots and loop/defer scopes). The currently implemented C17 function ABI supports only statically resolved functions with `i64` parameters and `i64` results; it does not yet model nested-function closure environments or aggregate captures. These declarations therefore remain a concrete Stage1/Stage2 blocker.

Other unresolved gates include cross-file import resolution in the selfhost compiler, complete collection ABI (the present C array is fixed-capacity/by-value), runtime semantics for every bootstrap construct, and independent execution of the compiler-authored corpus. A green Stage0 reference-host test is not equivalent to a Stage2 test.

## Current Python-free path

The native CMake build compiles and tests `reaper-bootstrap-evidence` without Python. The existing `native-python-absent.yml` route still exercises the native C expression compiler. It does not run `selfhost/compiler.rpr` as a native compiler. Stage0 Reaper corpus execution still uses the Python reference host until a standalone Reaper seed is available.
