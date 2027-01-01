# Reaper-only architecture — Reaper

**Status:** MIGRATION_IN_PROGRESS  
**Canonical implementation language:** Reaper (.rpr)  
**Executable adoption contract:** reaper/portfolio_adoption_v1.rpr  
**Executable profile test:** reaper/tests/portfolio_adoption_v1_tests.rpr  
**Detailed cutover plan:** docs/REAPER_ONLY_MIGRATION_V1.md  
**Portfolio migration plan:** docs/REAPER_ECOSYSTEM_MIGRATION_V1.md

## Ownership

Reaper is the sole implementation language and source of truth for grammar, semantics, diagnostics, typed IR, optimizer, bytecode, VM, standard library, compiler, native code generation, object/executable writers, linker, loader, CLI, REPL, Studio, LSP, DAP, package tooling, build graph, tests and release automation.

All first-party application behavior, domain policy, workflow orchestration, validation, generators and repository tooling are implemented in Reaper modules. Clients consume the one shared semantic/compiler/runtime authority; they do not fork a second parser, type checker, VM or backend.

## Native means Reaper-generated binary output

Reaper itself performs instruction selection, register allocation, stack/frame layout, relocation handling, symbol resolution, object serialization, executable layout, target ABI lowering, runtime dispatch and deterministic artifact provenance. An external C compiler, assembler, linker or runtime is not part of the target architecture.

Permitted non-source contracts are limited to CPU ISA/calling conventions, OS syscall/process/memory/loading ABIs, ELF/PE/Mach-O format specifications, firmware handoff and device-register interfaces. All adapters and policy around those contracts remain in Reaper. C/C++, Rust, .NET, Zig, Python, CMake and other implementation/tooling languages are migration debt, not native exceptions.

## Current migration blockers

The current tree still contains a large C/C++ and CMake implementation surface, a C17 compiler-output path, GAS assembly emission intended for an external assembler/linker, Python package/workflow metadata, and translated .rpr modules containing host-language escape markers.

The public selfhost/compiler_authority.rpr facade is being moved to return verified reaper.ir.v1 artifacts rather than C source. That does not yet retire the C17 emitter inside compiler.rpr, the C runtime or the CMake build. The native x86-64/ELF writers are bounded slices; complete language coverage and self-hosted clean-room bootstrap remain unproven.

## Required acceptance gates

1. Exactly one Reaper-owned grammar, semantic model, diagnostic catalog and typed IR.
2. Every advertised runtime construct has positive, negative, boundary and recovery tests.
3. Every advertised native construct is lowered by Reaper into target instructions and binary objects.
4. No foreign-language implementation, runtime, build, package, test or release dependency remains.
5. Shared golden fixtures prove reference VM and native runtime observable parity.
6. Reaper-native build, test, package, install, rollback and release work without C/C++, Python, CMake or external assemblers.
7. A clean host bootstraps from a signed Reaper stage-0 executable; stage 1 and stage 2 rebuild deterministically.
8. The Reaper-authored tracked-tree inventory gate reports zero foreign implementations and zero translated-host markers.
9. Legacy sources are retired only after all callers have migrated and parity/rollback evidence is recorded.

## Local contract checks

Run with a verified Reaper stage-0/compiler:

~~~text
reaper --check reaper/portfolio_adoption_v1.rpr
reaper reaper/tests/portfolio_adoption_v1_tests.rpr
reaper selfhost/reaper_only_cutover_tests.rpr
~~~

A passing policy test verifies that the migration contract is encoded consistently. It is not a substitute for compiling and executing the complete suite. The repository remains MIGRATION_IN_PROGRESS until the clean-room acceptance gates pass.
