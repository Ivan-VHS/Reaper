# Reaper ecosystem migration: 3,045 source files

**Contract:** `reaper.ecosystem-migration/3045.v1`  
**Owner:** Reaper  
**Status:** baseline inventory verified; code migration not yet executed  
**Baseline:** 2026-12-15  
**Machine-readable inventory:** [`migration/reaper-ecosystem-3045.inventory.v1.json`](../migration/reaper-ecosystem-3045.inventory.v1.json)  
**Executable Reaper ledger:** [`migration/reaper-ecosystem-3045.rpr`](../migration/reaper-ecosystem-3045.rpr)

## 1. Objective

Make Reaper the canonical implementation language for the requested source corpus across the ten accessible `Ivan-VHS` repositories. The target is not a bulk extension rename. It is a semantics-preserving migration in which Reaper owns behavior, types, contracts, control flow, errors, resource lifetimes and capability requests.

The existing 1,111 `.rpr` files are part of the baseline and must be retained. The 3,045 legacy-language files are the migration input, not a number of already-converted files.

## 2. Verified baseline

The inventory was taken from each repository's recursive Git tree on its `main` branch. The repository tree SHAs are recorded in the JSON manifest so the counts can be reproduced and compared against later revisions.

| Repository | Python | C + headers | C++ + headers | Rust | JS/TS | Shell | Existing .rpr | Legacy total |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Pytyliki | 111 | 388 | 0 | 2 | 13 | 6 | 26 | 520 |
| Reaper | 459 | 252 | 0 | 0 | 21 | 5 | 765 | 737 |
| OPlague | 219 | 7 | 0 | 20 | 7 | 4 | 11 | 257 |
| VentuSample | 81 | 35 | 123 | 0 | 7 | 4 | 9 | 250 |
| DAK repository | 524 | 359 | 97 | 0 | 71 | 27 | 234 | 1,078 |
| Kaskad | 32 | 22 | 0 | 0 | 21 | 3 | 12 | 78 |
| Ynifed | 29 | 25 | 0 | 0 | 1 | 4 | 27 | 59 |
| MEMENTO | 5 | 19 | 1 | 0 | 1 | 1 | 9 | 27 |
| SAM | 10 | 10 | 0 | 2 | 6 | 6 | 18 | 34 |
| Kungen | 3 | 0 | 0 | 0 | 1 | 1 | 0 | 5 |
| **Total** | **1,473** | **1,117** | **221** | **24** | **149** | **61** | **1,111** | **3,045** |

Counts include implementation, test, example and repository-tooling files with the requested extensions. They do not count documentation, JSON data/contracts, workflow YAML, image assets or build metadata. JS/TS includes `.mjs`; shell includes `.sh` and PowerShell files. The DAK string above identifies the repository name only; the operating-system name remains **Duck**.

## 3. Required Reaper capabilities

A source file is not migrated until the Reaper implementation can express and execute its behavior without delegating application semantics to the original language. The capability programme is cumulative:

1. **Language and type system:** first-class records/structs, enums and tagged unions, generics, traits/interfaces, explicit visibility, typed function signatures, closures, pattern matching, error/result propagation, modules and package boundaries.
2. **Memory and resource model:** ownership, borrowing/lifetimes, deterministic destruction, arenas, pinning, caller-owned buffers, atomics, explicit alignment, checked arithmetic and target-sized integer types. Integer widths, overflow and bitset capacity must be defined by target contracts rather than arbitrary small fixed ceilings.
3. **Runtime and standard library:** text/bytes, maps/sets, iterators, streams, JSON/CSV/binary codecs, filesystem, process, environment, clock, sockets, synchronization, cancellation, test/benchmark harnesses and deterministic serialization.
4. **Native compilation:** one verified canonical IR for tree-walk, VM and AOT; full control-flow graphs; typed calls and aggregates; register allocation; object emission/linking; target profiles; unwind/error paths; debug information; stable DABI64 layouts and source maps.
5. **System and hardware expression:** explicit capability-checked operations for memory, MMIO, DMA, IRQ, storage, graphics, audio/DSP, network, process and device services. Reaper defines the request and semantics; a privileged OS, driver or target adapter supplies authority and hardware access. Source code must never gain privilege merely by compiling.
6. **Developer and delivery tools:** package manager and lockfile, formatter, linter, language server, debugger, profiler, test runner, build graph, incremental cache, documentation generator and reproducible release tooling.
7. **Compatibility adapters:** source frontends for Python, C, C++, Rust, JS/TS and shell that recover syntax and types into a canonical migration IR, preserve source locations and report constructs that need manual decisions.

The current Reaper grammar, self-host compiler, VM and native code generator are not yet feature-complete enough to claim this replacement. In particular, the checked-in compiler pipeline currently documents a narrow subset, and a supported tree-walk construct does not automatically imply VM or native parity.

## 4. Migration method

For every legacy file, record its repository/path, language, symbols/API, dependencies, external effects, memory/resource assumptions, tests and target platform. Then:

1. Parse the original file with a language-aware frontend. Do not use regex-only rewriting as a semantic translator.
2. Convert declarations and control flow to a versioned, typed, source-mapped migration IR.
3. Generate idiomatic `.rpr` modules and preserve public API contracts. Related C/header pairs may become one Reaper module, but every original file must retain a traceable migration record.
4. Run legacy and Reaper implementations against the same fixtures. Compare return values, output bytes, errors, event ordering, resource release and declared side effects.
5. Add positive, negative, boundary, fuzz and regression cases. Run target-specific performance and memory tests where relevant.
6. Switch the caller to Reaper only after its required backend and platform capabilities are available.
7. Retire the old implementation only after all dependants are switched and a clean build/test run succeeds without the old runtime.

A translator must emit an explicit `unsupported` or `manual-review` record for macros, inline assembly, undefined behavior, reflection, dynamic code loading, shell semantics, unsafe blocks, browser/OS APIs or other constructs whose behavior cannot be proven. It must never silently substitute a stub, drop an effect or narrow an integer.

## 5. Repository execution order

- **Reaper first:** expand the semantic core, self-hosting compiler, canonical IR, verifier, VM, standard library and native AOT path. This is the prerequisite for every other repository.
- **Pytyliki and the DAK repository:** migrate low-level APIs and system behavior to explicit Reaper contracts and target-aware lowering. Keep privilege and device access behind qualified OS/driver boundaries.
- **VentuSample and OPlague:** migrate audio/DSP, plugin, security and platform logic with numerical, latency, isolation and ABI parity tests.
- **Kaskad, Ynifed, MEMENTO and SAM:** migrate scientific/data, orchestration, memory and service logic against deterministic fixtures and schema contracts.
- **Kungen:** migrate executable tooling and validation; preserve source material, documentation, visual assets and data as data rather than pretending they are program logic.

This order is a dependency order, not permission to skip per-module qualification.

## 6. Completion gates

A repository may be called migrated only when all of the following are true:

- Every in-scope legacy source file has a Reaper replacement or an explicitly approved non-migratable platform boundary, with a path-level traceability record.
- All public functions, types, error cases and observable effects have parity evidence.
- The canonical Reaper compiler/VM/native backend accepts the migrated source on every target the repository claims to support.
- The repository's normal CI, tests, packaging and release workflows no longer require a legacy language runtime for product behavior.
- A clean checkout can build, test and package the project with the documented Reaper toolchain and approved platform adapters.
- Legacy implementation files are removed only after these checks pass; history and migration receipts remain auditable.

## 7. Current status

The baseline is verified; **0 of 3,045 legacy files are counted as converted or parity-qualified by this workstream**. Existing `.rpr` files are preserved and are not counted as replacements for unrelated code. The Reaper ledger module checks the aggregate inventory so future migration receipts cannot silently drift from the baseline.

This contract deliberately distinguishes inventory, translation, qualification, cutover and retirement. A generated `.rpr` file that merely parses, a wrapper that calls the legacy implementation, or a renamed file is not a completed migration.
