# Reaper Self-Contained Toolchain v1

**Goal:** Reaper is the only programming language needed to develop, compile, test, package, install and release Reaper and its native applications.  
**Status:** architecture and admission contract are committed; independence is not yet achieved.

## 1. Final invariant

A normal Reaper build graph contains Reaper source (`.rpr`), versioned Reaper data/contracts, target machine metadata, and platform binary interfaces. It must not require Python, C/C++, Rust, JavaScript/TypeScript, Java/Kotlin, Swift, Go, C#, PHP, Ruby, Lua, Zig, Haskell, Erlang/Elixir, PowerShell/Bash, an external assembler, or any other language compiler/interpreter/runtime.

The same rule applies to tests, documentation tooling, code generators, package management, installation, release signing orchestration and recovery tooling. A project is not self-contained if its compiler is Reaper but its test runner or packaging scripts still require Python, Node, Bash or a C toolchain.

## 2. The unavoidable bootstrap root

A compiler cannot execute before a machine-code executable exists. The practical solution is a trusted **stage-0 Reaper compiler binary**, distributed as a signed, target-specific artifact with:

- the exact Reaper source commit and source digest from which it was produced;
- target CPU/ISA, executable format, platform ABI and runtime profile;
- compiler version, build recipe digest and dependency manifest;
- artifact SHA-256 digest and release signature;
- a reproducibility record linking it to the prior Reaper compiler stage.

Stage 0 must be an already-built Reaper compiler executable; it is not a dependency on Python, C or another source-language compiler. No such binary seed is attached to the latest published preview release yet, so the current project cannot start a fully Reaper-only clean-room bootstrap from the published release artifacts. A new machine starts from this verified binary and Reaper source. The seed is a binary trust root, not a foreign language toolchain.

The CPU ISA, executable file format, firmware entry contract and operating-system syscall ABI are unavoidable machine/platform interfaces. They are not additional programming languages. Reaper must generate target instructions and binary structures directly rather than requiring textual Assembly or a foreign assembler.

## 3. Required stage chain

| Stage | Input | Required output | Acceptance |
|---|---|---|---|
| 0 — Reaper seed | signed stage-0 Reaper compiler binary | runnable Reaper compiler/runtime | signature, digest, target and provenance verified |
| 1 — self compile | Reaper compiler sources and standard library | stage-1 compiler | built and tested by stage 0 |
| 2 — reproducible rebuild | same Reaper sources | stage-2 compiler | stage 1 and stage 2 outputs are byte-identical, or have a documented deterministic normalization |
| 3 — foreign-toolchain-free build | clean host with stage-0/1 Reaper and platform ABI only | compiler, runtime, standard library and tools | no foreign compiler/interpreter/assembler/runtime invoked or required |
| 4 — native Reaper tests | Reaper-native test runner and test sources | complete test report | tests run without Python unittest, CTest, Node or shell scripts |
| 5 — Reaper release | Reaper package/build/signing workflow | installable target artifacts | clean-checkout release succeeds with foreign toolchains absent |

A later stage can never pass while an earlier stage is incomplete. The release process records all inputs and outputs in a versioned Reaper build manifest.

## 4. Components that must be Reaper-owned

The closure set is versioned in `selfhost/bootstrap_contract.rpr`:

1. Lexer, parser, diagnostics, type/effect/ownership analysis and canonical typed IR verifier.
2. Bytecode format, independent verifier, VM, deterministic scheduler and bounded resource accounting.
3. Standard library, memory/resource model, modules, package resolver, formatter and language server.
4. CLI, REPL, native test runner, coverage/fuzz orchestrator and benchmark runner.
5. Build planner, dependency lock, archive/package writer, installer and release manifest.
6. Direct machine-code backend per supported ISA; object writer for required executable formats; symbol and relocation resolver; static linker; bounded loader. A narrow Reaper-native ELF64 x86-64 ET_REL writer now serializes one .text section and a symbol table without relocations.
7. Platform ABI adapters for process entry, file/console access, clock, entropy, memory, threads, synchronization and device capabilities.
8. Self-host verification, a Reaper-native artifact-digest verifier, signature verifier, build-provenance verifier and deterministic release orchestration. The current `stage0_signature_verified` field is only an admission attestation; it is not itself a cryptographic signature check. Those verifier components must exist and pass before the field can be trusted.

No component is complete solely because a `.rpr` file exists. Each one requires Reaper-native tests and target evidence.

## 5. No textual Assembly or generated foreign source

The native backend lowers typed Reaper IR into target instructions and writes object/executable bytes directly. Assembly mnemonics can exist as internal opcode names or diagnostics, but no external assembler is required. Generated C, Rust, JavaScript or another source file is not an acceptable final backend output.

External binary formats remain binary contracts. ELF/PE/COFF headers, relocations, calling conventions and syscall numbers are target metadata, not source-language dependencies.

## 6. Data and external protocols

JSON, YAML, SQL, HTML, CSS, Markdown and Dockerfile must not be required as implementation languages or toolchains. Where compatibility is required, Reaper owns bounded readers/writers and speaks the relevant binary/protocol interfaces directly. A browser or external database may still define its own protocol and data semantics; Reaper does not need their source-language compiler to communicate with them.

Human-authored documentation and external interchange files may remain files. The restriction concerns executable/build dependencies, not deleting data formats that other systems require.

## 7. Current measured state

The Reaper source tree now has a Reaper-authored source-to-bytecode expression path: `lexer.rpr` tokenizes source, `parser.rpr` returns an expression AST, `bytecode.rpr` lowers and verifies it, and `native_expression_pipeline.rpr` executes the bytecode in the bounded scalar VM. The Reaper-authored x86-64 path separately parses source expressions and emits a narrow ELF64 machine-code artifact. The repository also contains broader program parsers, semantic/type modules, typed IR, lowering and optimizer slices. A Reaper-native bootstrap admission contract defines the no-foreign-toolchain rule. The ELF64 writer and an independent Reaper-written structural verifier are integrated into the object pipeline: the writer emits x86-64 ET_REL bytes for a single `.text` section and symbol table, while the verifier re-reads the serialized header, section table, strings and symbols and rejects out-of-bounds or inconsistent objects. `selfhost/x86_64_codegen.rpr` additionally connects the Reaper-authored tokenizer and expression parser to native emission. It emits `MOVABS RAX, imm64; RET` for the checked i64 constant-expression subset and can return the first two System V AMD64 integer arguments from `RDI`/`RSI`. The resulting machine bytes are packaged as an ELF64 object.

However, current CI still launches `.rpr` programs through the Python reference interpreter, the native build still contains a C17 track, and the compiler's native emitter still generates C17 for a narrow subset. The native source-to-object path currently supports constant integer expressions (`literal`, unary minus, and constant `+`, `-`, `*`) by folding them in Reaper and emitting a `MOVABS`/`RET` function. A separate function entry path can return one of up to six integer ABI arguments, with tests covering the `RDI` and `RSI` cases. The bytecode pipeline, unlike the native machine-code subset, also executes runtime argument arithmetic such as `input + 5` through the Reaper VM. `selfhost/reaper_test_runner.rpr` statically imports a deterministic suite of Reaper conformance programs and produces one aggregate success marker. CI now explicitly checks and executes this runner on both the reference engine and VM. The workflow command and outer test harness are still Python-hosted; the Reaper-authored runner does not yet replace the external process/test host. Neither path yet lowers arbitrary whole-program IR or runtime arithmetic to native instructions. The ELF writer does not yet accept relocations or multiple sections; PE/COFF, the linker, executable loader, native Reaper test runner and reproducible stage-0/1/2 self-build chain are not complete. The bootstrap contract therefore evaluates the current project as `PARTIAL`, not `SELF_CONTAINED`.

These legacy components remain temporary verification aids. They must be replaced before the project can claim the invariant above; deleting them now would remove the only current build/test path rather than create independence.

## 8. Tracked dependency blocker census

The latest published preview release is `preview-2026-12-04` (published 2026-12-05): its release metadata identifies it as source-only and contains no binary assets. There is therefore no released Reaper stage-0 compiler executable currently available as the bootstrap seed. The current branch contains 2,557 tracked files. The machine-readable snapshot is `language-fabric/v2/reaper-self-contained-blockers.v1.json` with its schema beside it. Counts are tracked-file counts, not a claim that every file is invoked in every build stage:

| Surface | Tracked files | Current blocker |
|---|---:|---|
| Python | 458 | Reference compiler/runtime, CLI, tests, validators and packaging |
| C + headers | 252 | C17 runtime/compiler, native services and C-emitting backend |
| JavaScript + MJS | 20 | CI/repository validators and contract tooling |
| Bash | 4 | Verification and platform scripts |
| PowerShell | 1 | Windows screenshot/host automation |
| Java | 2 | BAV implementation/test artifacts |
| CMake and CMakeLists | 7 | Native build graph and C17 test/build orchestration |
| Reaper `.rpr` | 778 | Canonical source and growing self-hosting implementation |
| JSON | 315 | Data, schemas and manifests |
| Markdown | 536 | Human-authored documentation |
| GitHub Actions YAML | 84 | Workflow descriptors consumed by GitHub Actions |

The Python, C, JavaScript/MJS, Bash, PowerShell and Java source/tooling groups must be migrated, replaced or proven to be non-executable fixtures. The build pipeline additionally needs Reaper-owned replacements for CMake and Python package tooling. The detailed inventory records representative paths, replacement ownership and retirement evidence.

JSON, Markdown and GitHub Actions YAML are retained as external data/document/workflow contracts where other systems require those formats. Reaper must own generation, validation and transformation; their continued presence does not mean Reaper needs a foreign programming-language compiler or runtime. Reaper's own SHA-256 and HMAC-SHA-256 primitives now cover artifact digests and keyed integrity; HMAC is not a public-key release signature. The same distinction applies to HTML/CSS, SQL and Dockerfile from the original 29-surface inventory.

A suffix count alone is not enough to delete files. A source group is retired only after its build/test/package/release call sites have been replaced and a clean checkout proves the new Reaper path works with the corresponding toolchain absent.

## 9. Conformance rule

The build/release gate rejects:
- any declared foreign language compiler/interpreter/assembler/runtime dependency;
- any build or test script that must execute under a foreign language runtime;
- missing or invalid stage-0/compiler source digests;
- skipped bootstrap stages;
- incomplete Reaper-owned components;
- non-reproducible stage-1/stage-2 outputs;
- native binaries whose target ABI, symbol/relocation tables or provenance fail verification.

A Reaper release may claim **SELF_CONTAINED** only when all six bootstrap stages and every required component are proven on a clean target host without foreign language toolchains installed.

## 10. Next implementation order

1. Complete and independently test the scalar Reaper bytecode VM; add general calls, CFG branches, loops, aggregates and effect opcodes.
2. Finish the Reaper-authored frontend and canonical typed IR/CFG verifier, including ownership, effects and source-map parity.
3. Expand the x86-64 backend from constant expressions and simple argument returns to verified typed IR operations, stack slots, checked arithmetic and control-flow blocks; then extend ELF64 to multiple sections and relocations, implement symbol resolution/static linking and a bounded executable loader. Add PE/COFF only when a real target requires it.
4. Implement the native Reaper runtime and CLI, then transfer the test runner from the current static-import bootstrap suite to native Reaper process/file execution so tests run without Python.
5. Add a signed Reaper stage-0 compiler release and stage-1/stage-2 reproducible self-build.
6. Port package, build, documentation and release automation into Reaper.
7. Remove C/Python/Node/shell toolchain requirements from the final workflows only after a clean-room build and release pass.

