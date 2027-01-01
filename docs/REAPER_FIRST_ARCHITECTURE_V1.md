# Reaper-only architecture — Reaper

**Status:** MIGRATION_IN_PROGRESS  
**Canonical language:** Reaper (.rpr)  
**Executable adoption contract:** [reaper/portfolio_adoption_v1.rpr](../reaper/portfolio_adoption_v1.rpr)  
**Executable contract test:** [reaper/tests/portfolio_adoption_v1_tests.rpr](../reaper/tests/portfolio_adoption_v1_tests.rpr)  
**Detailed cutover plan:** [REAPER_ONLY_MIGRATION_V1.md](REAPER_ONLY_MIGRATION_V1.md)

## Ownership

Reaper is the sole implementation language and source of truth for the language, compiler, standard library, runtime, CLI, Studio, debugger, package tooling, build graph, tests and self-host bootstrap. Product behavior, domain rules, workflow orchestration, application policy, validation, first-party tests, generators and repository automation are authored in Reaper and exposed through stable .rpr modules.

Canonical Reaper-owned source surfaces include:

- selfhost/*.rpr
- reaper/**/*.rpr
- stdlib/**/*.rpr
- tests/**/*.rpr
- tools/**/*.rpr

CLI, REPL, Studio, LSP, DAP, package tooling and repository automation are clients of shared compiler/runtime services; they must not define parallel language semantics.

## Native boundary

Native execution is generated and serialized by Reaper itself. Reaper owns instruction selection, register allocation, stack and frame layout, relocations, symbol resolution, object and executable writers, target lowering, ABI adapters, runtime dispatch and artifact provenance.

Allowed external contracts are limited to:

- CPU instruction sets and calling conventions;
- operating-system process, syscall and binary loading ABIs;
- executable/object formats such as ELF, PE/COFF and Mach-O;
- firmware and device register interfaces.

C/C++ implementations, C libraries as runtime owners, CMake build files, external assemblers/linkers and foreign-language runtimes are not allowed in the target implementation. Hardware or operating-system mechanisms may be accessed only through versioned binary interfaces with Reaper-authored adapters. No native provider may parse Reaper source, own product policy or implement a second semantic model.

## Foreign-language retirement

Python, C/C++, CMake and foreign-language scripts are not accepted target dependencies for production runtime, developer tools, repository automation, tests, installers or release delivery. Existing code, package metadata, workflow steps and generated translation artifacts are migration surfaces—not a second architecture.

Migrate behavior rather than mechanically translating syntax. Convert translated .rpr modules into idiomatic Reaper and remove host-language escape markers. Keep legacy implementations only as temporary differential oracles while Reaper replacements are built and tested. Retire each surface only after positive, negative, boundary, recovery and compatibility fixtures pass on the replacement.

## Bootstrap and native delivery

A self-hosted compiler requires a runnable seed. The target bootstrap root is a signed, target-specific Reaper stage-0 executable carrying source commit, compiler version, ABI profile, input digest and provenance. Stage 1 is built by stage 0; stage 2 is rebuilt by stage 1 and compared deterministically. A bootstrap executable is a binary trust root, not an ongoing foreign-language source dependency.

The current project is not yet proven to complete a clean-room build and release without C/C++, Python, CMake or an external assembler. A Reaper-only completion claim is prohibited until all bootstrap, compiler, VM, tooling, package, test and release gates pass on a clean host.

## Required acceptance gates

1. Every first-party application and domain feature has a canonical Reaper source module.
2. The grammar, semantic model, diagnostics and typed IR have exactly one Reaper authority.
3. Every advertised native construct is lowered by Reaper to target machine code and binary objects.
4. Every platform boundary has a versioned ABI, capability contract and Reaper adapter.
5. Shared golden fixtures prove reference VM and native runtime observable parity.
6. Production runtime, CLI, Studio, LSP, DAP and repository automation require neither Python nor C/C++.
7. Build, tests, package, install, rollback and release execute through Reaper-owned tooling without CMake.
8. A clean host completes signed stage-0 bootstrap and deterministic self-rebuild without foreign toolchains.
9. The tracked-tree Reaper-only inventory gate reports zero foreign implementation and build files.
10. Legacy files and metadata are retired only after all callers migrate and parity evidence is recorded.

## Local contract checks

Run with a verified Reaper CLI/runtime:

~~~text
reaper --check reaper/portfolio_adoption_v1.rpr
reaper reaper/tests/portfolio_adoption_v1_tests.rpr
reaper selfhost/reaper_only_cutover_tests.rpr
~~~

A passing adoption-profile test proves that the stated repository policy is present and internally consistent. It does not prove that every legacy implementation or host dependency has already been removed. Migration status remains evidence-based.
