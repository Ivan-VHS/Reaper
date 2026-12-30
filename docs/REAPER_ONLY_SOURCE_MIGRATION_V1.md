# Reaper-only source migration standard v1

**Status:** approved migration target; repository conversion is not complete.  
**Effective snapshot:** 2026-12-30 (repository-scope refresh; the historical source inventory below remains the 2026-12-11 snapshot).  
**Canonical language:** Reaper, `.rpr`.  
**Repository scope:** all 12 repositories visible to the connected GitHub account on 2026-12-30.  
**Machine-readable policy:** `language/ecosystem-reaper-only-policy.v1.json`.  
**Evidence schema:** `schemas/reaper-only-migration-evidence.v1.schema.json`.

## 1. Decision

Reaper is the sole authored programming language for repository-owned application and system logic across the Ivan-VHS ecosystem. This includes product code, kernel and user-space policy, GUI behavior, CLI commands, services, automation, validators, generators, tests, build helpers, migration tooling and internal libraries.

A repository may keep its own domain modules and ownership boundaries. It may not keep a second owner-authored programming language as the long-term implementation language. Cross-repository integration uses canonical Reaper modules and versioned data/ABI contracts; it does not require moving all source files into the Reaper repository.

This standard supersedes earlier language-unification wording wherever it allowed repository-owned executable logic to remain permanently implemented in Python, C/C++, Rust, Go, Java, JavaScript/TypeScript, Swift, Lua, SQL scripts, shell, PowerShell or a repository-specific DSL.

## 2. Scope and exclusions

**Must become Reaper source (`.rpr`):**
- application, business, mathematical-computation and system behavior;
- kernel and user-space policy, device orchestration and platform services;
- GUI interaction logic, CLI/REPL behavior, event handlers and application workflows;
- libraries, validators, generators, test logic, test runners and repository automation;
- source-level programs currently expressed in OPL/OPLAG, YNI/YNF, QCS, GodRa, Iron, Pytyliki DSL, Forth, Lisp or other repository-specific DSLs.

**Remain declarative or content artifacts unless they contain embedded executable logic:**
- JSON/YAML/TOML manifests and schemas, lockfiles, package metadata and workflow definitions;
- Markdown, LaTeX, mathematical proofs and research text;
- HTML/CSS/QSS assets, SVG, images, audio, sample packs and other product content;
- licenses, notices, provenance and third-party attribution.

Declarative files are not a loophole for hiding executable behavior. Inline shell/PowerShell/JavaScript in workflow or configuration files is migration scope and must be inventoried separately.

Third-party dependencies are not to be copied and rewritten merely to claim language purity. Their source and license remain with their owners; repository-owned adapters and integration logic must be Reaper. Any retained external runtime must be explicitly declared and must not be required to execute repository-owned product logic at completion.

Generated machine code is an output, not a second source language. Hand-authored C/C++/Rust/Go/etc. and assembly implementation files are transitional migration inputs, not permanent product logic. Temporary compiler/bootstrap substrate may be retained only while its Reaper replacement is being built and verified; every such file must have an owner, replacement target and retirement gate.

## 3. Baseline inventory

The historical nine-repository main-branch snapshots from 2026-12-11 contain **4,275 tracked code/DSL files** in the recognized source extensions: **1,094 Reaper-profile source files** and **3,181 legacy-language files**. These figures are retained as a historical migration baseline; they are not counts for the expanded 12-repository scope and are not a claim that every file is executable product code.

Each repository has a path-level inventory at `.migration/reaper-only-source-inventory.v1.json`. It records the source path, blob SHA, byte size, detected language, role and initial migration state. The snapshot tree SHA is pinned in each inventory. The inventory is intentionally conservative: third-party/generated ownership is not inferred, and embedded scripts inside declarative files require a separate review.

| Repository | Tracked source/DSL files | Existing Reaper-profile files | Legacy files |
|---|---:|---:|---:|
| Reaper | 1,501 | 755 | 746 |
| Pytyliki | 616 | 26 | 590 |
| DAK | 1,322 | 234 | 1,088 |
| OPlague | 276 | 11 | 265 |
| VentuSample | 268 | 9 | 259 |
| Kaskad | 97 | 12 | 85 |
| Ynifed | 85 | 20 | 65 |
| MEMENTO | 43 | 9 | 34 |
| SAM | 67 | 18 | 49 |
| **Total** | **4,275** | **1,094** | **3,181** |


### 3.1 Expanded repository scope — 2026-12-30

The current connected scope is 12 repositories: Reaper, Pytyliki, DAK, VentuSample, OPlague, Kaskad, Kungen, Potreby, DIND, Noi, SAM and Builder-UPT. The older inventory table immediately above remains the nine-repository snapshot from 2026-12-11; the five added product repositories have not been silently folded into those historical counts.

Each consumer repository has a pinned full-Reaper integration branch named `integration/reaper-toolchain-2026-12-30`. SHA-1-compatible repositories attach Reaper as a gitlink at `ecosystem/Reaper`; SHA-256 object-format repositories check out the same complete upstream commit into that path in CI. Details and per-repository boundaries are specified in [Reaper ecosystem embedding v1](REAPER_ECOSYSTEM_EMBEDDING_V1.md).

This is a toolchain attachment and conformance baseline, not a completed source migration. The full repository-owned executable code inventory and the per-component migration receipts still have to be reconciled across the expanded scope.

## 4. Required Reaper toolchain foundation

The migration is blocked until the Reaper toolchain can support the work being transferred. The following are required capabilities, not assumptions about the current implementation:

1. A normative lexer/parser, recoverable diagnostics, byte-accurate source spans and stable error codes.
2. Name/module resolution, package semantics, typed AST, type/effect analysis and explicit capability checking.
3. Canonical typed IR, source maps, an independent verifier and stable serialization.
4. A versioned bytecode format, bounded VM, deterministic execution and resource accounting.
5. Reaper implementations of the standard library needed by the repositories: collections, strings, binary readers/writers, filesystem, process, database, networking, crypto, concurrency, GUI, audio/DSP and testing. Every host interaction is an explicit effect with a bounded adapter.
6. A qualified native code generator for the required host and target ABIs, including system intrinsics, memory layout, calling conventions, exceptions/interrupt boundaries where applicable, and a documented route to native executable and kernel images.
7. Reaper-owned CLI, REPL, formatter, package/build/test runner, LSP and debugger. Existing Python/C implementations remain bootstrap only until parity is demonstrated.
8. Reaper source and conformance suites sufficient to compile, test and package Reaper itself from a clean checkout.

A syntax fixture or a partial C backend is not a complete toolchain. Every feature is marked `implemented` only after a runnable end-to-end path and positive, negative, boundary and regression evidence exist.

## 5. Migration method

Migrate vertical slices, not file extensions:

1. **Inventory:** assign every source path an owner, behavior description, target Reaper module, dependencies and risk class. Identify embedded scripts and generated/vendor files.
2. **Specify:** capture observable inputs/outputs, errors, ordering, numerical tolerances, resource bounds, side effects, persistent formats, CLI/UI behavior and security invariants.
3. **Implement:** add the Reaper module and tests. Preserve public module names or provide a versioned compatibility adapter.
4. **Differentially verify:** run old and Reaper implementations over the same golden, randomized, malformed-input and boundary fixtures. Compare outputs, errors, ordering, side effects and deterministic artifacts.
5. **Preserve boundaries:** keep ABI layouts, calling conventions, binary formats, file schemas, protocol versions and data migrations compatible. Use explicit adapters while callers are switched.
6. **Switch consumers:** update imports, package manifests, build graphs, CI jobs, GUI/CLI entry points, deployment and documentation to use Reaper.
7. **Prove clean builds:** build and test from a clean environment with legacy language runtimes and compilers absent. Reaper compiler/bootstrap artifacts must be pinned and checksummed.
8. **Retire:** only then remove the legacy implementation and its runtime/development dependency. Preserve the migration receipt, source provenance and rollback record.

Each migrated component must record its source commit, replaced paths, Reaper target paths, conformance vectors, ABI/format results, CI runs and reviewer approval. A port is not complete merely because the new source parses.

## 6. Compiler self-hosting and no-legacy build

Reaper itself must be migrated before it can enforce a Reaper-only ecosystem build. The current Python reference runtime and partial native C17 path are bootstrap implementations; they are not evidence of self-hosting or native parity.

Use a staged bootstrap:
- **Stage 0:** a pinned, checksummed Reaper compiler executable used only to bootstrap.
- **Stage 1:** compile the compiler, VM, standard library and test runner from Reaper source.
- **Stage 2:** rebuild Stage 1 with Stage 1 and compare deterministic outputs, semantic tests and compiler artifacts.
- **Clean-host gate:** compile and test the full ecosystem with Python, Node.js, Java, Go, Rust, C/C++ and other legacy language toolchains unavailable. Platform SDKs and system linkers may remain where they are target toolchain components, but no repository-owned logic may require a legacy language runtime.

Only after Stage 2 is reproducible and the clean-host gate passes can the Python/C/C++/Rust/other compiler bootstrap source and its runtime dependencies be retired. Reaper-generated native artifacts must have source maps and reproducible provenance.

## 7. ABI, data and behavior preservation

Migration must not silently change:
- C ABI/DABI64 layouts, symbol names, ownership, alignment, buffer lifetime, error codes or calling conventions;
- kernel entry points, syscall numbers, interrupt descriptors, device protocols or boot image layout;
- JSON/SQLite/SQL record shape, migrations, file formats, pack manifests, WAV/MIDI output or checksums;
- numeric overflow, floating-point tolerances, sample ordering, deterministic seeds and timing;
- GUI interaction semantics, accessibility, keyboard shortcuts, CLI flags, exit codes and diagnostics;
- authorization, privilege boundaries, capability grants, read-only guarantees and resource limits.

Where a new implementation intentionally changes a contract, create a versioned migration with compatibility tests and explicit approval. Do not paper over behavior differences by weakening or deleting old tests.

## 8. Legacy retirement gate

A legacy source file may be deleted only if all are true:
- inventory and ownership are complete;
- a Reaper replacement covers the full behavior;
- differential behavior and boundary tests pass;
- ABI, protocol and persistent-format compatibility is proven;
- the full test matrix and security/license review pass;
- clean build succeeds without the old runtime/compiler;
- dependency and packaging audits show no remaining need for that language;
- rollback/recovery is documented and owners approve.

The executable policy is `migration/legacy_retirement_gate.rpr`. Its result is a decision input, not an automatic delete command. A human-reviewed migration evidence record must conform to `schemas/reaper-only-migration-evidence.v1.schema.json`.

## 9. Repository-specific migration fronts

- **Reaper:** self-hosting compiler, VM, standard library, CLI, Studio/GUI, LSP/DAP, test runner and removal of Python/C bootstrap paths.
- **Pytyliki:** processor, memory, numerical and DSP primitives, hardware inventory, diagnostics, ABI and conformance suites.
- **DAK:** boot, kernel, architecture code, drivers/interfaces, services, desktop/Mora, applications, package/build tooling and system tests.
- **OPlague:** bounded package/INF inspection, device evidence, security analysis, workbench UI and native adapters.
- **VentuSample:** deterministic generation, audio/DSP kernels, sample/pack workflows, GUI, render/export and audio golden tests.
- **Kaskad:** executable validators, arithmetic/checking tools, book and evidence workflows. Preserve mathematical source documents and proofs as content; do not rewrite proof prose as programs.
- **Ynifed:** repository graph, archive, decision records, SQLite/filesystem/Git integration, CLI and storage tests.
- **MEMENTO:** RIFT records, snapshots, persistence, graph relations, history, workspace GUI and storage compatibility.
- **SAM:** merge-queue coordinator, state machines, policy engine, automation, neural-contract logic, native adapters and queue/database tests.

## 10. Current completion status

The migration branches add a pinned path-level inventory, repository policy and this shared target standard. They do **not** convert the 3,181 legacy files, establish full Reaper toolchain parity or authorize deletion. All legacy retirement flags remain false until the evidence gates above pass.
