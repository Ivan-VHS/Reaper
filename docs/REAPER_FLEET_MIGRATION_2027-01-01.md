# Reaper fleet migration plan — 2027-01-01

**Status:** scope captured; source migration remains in progress.  
**Canonical authored language:** Reaper (`.rpr`).  
**Coordinator:** `Ivan-VHS/Reaper`.  
**Policy:** `language/ecosystem-reaper-only-policy.v2.json`.

## 1. Current connected scope

The 2027-01-01 inventory reads the recursive Git trees of the default `main` branch for all 13 repositories currently accessible to the connected GitHub account. The trees were not truncated.

| Repository | Owned responsibility | Tracked blobs |
|---|---|---:|
| Reaper | Compiler, runtime, standard library and orchestration | 20,849 |
| DAK | Operating system, kernel, drivers, services and desktop | 19,298 |
| Potreby | Game application and engine consumer | 11,319 |
| Pytyliki | Native processor, memory, ABI and diagnostics | 2,110 |
| VentuSample | Audio application, DSP and sample generation | 1,829 |
| OPlague | Device inspection, evidence and security workbench | 1,454 |
| Kaskad | Mathematical research, exact computation and evidence | 1,300 |
| SAM | Merge automation, queue policy and delivery coordination | 1,030 |
| Kungen | Catalogue, training and content workflows | 912 |
| DIND | Native desktop and animation application | 718 |
| Noi | Native media runtime and presentation | 489 |
| HopeYouRise | Reusable game engine and runtime | 300 |
| Builder-UPT | Build tooling and project generation | 199 |
| **Total** | **13 repositories** | **61,807** |

The 61,807 count is a count of *all tracked Git blobs*, not a source-code count. It includes documentation, JSON/YAML/TOML, images, audio, generated/vendor content and other assets. It must not be used as a claim that 61,807 source files need translation. The path-level source inventory and ownership classification are still required for a real conversion denominator.

Per-repository recursive tree SHAs and exact counts are recorded in the v2 policy manifest. They are a reproducible snapshot of the branches read during this run, not a statement that the repositories have stopped changing.

## 2. Target architecture

Reaper is the single authored language for repository-owned portable product and system logic after the relevant language/runtime capability is implemented and qualified. A repository keeps its domain ownership; Reaper modules and versioned adapters provide the cross-repository links.

- **Reaper:** semantics, application/domain policy, deterministic workflow logic, validators, orchestration, and the shared contracts/runtime.
- **Pytyliki:** native processor, memory, fixed-width, ABI and bounded system primitives, exposed to Reaper through versioned interfaces.
- **DAK:** kernel/boot/device and desktop behavior through explicit target-specific Reaper contracts; privileged operations remain capability-gated.
- **OPlague:** read-only device inspection/evidence rules and safe analysis; device access remains bounded by host adapters.
- **VentuSample:** generation, project/preset policy, render planning and validation; real-time/audio callback boundaries require sample-accurate parity before a native rewrite.
- **Kaskad:** Reaper-owned application workflow and executable validation; mathematical notation, proofs and research records retain their native content formats.
- **Potreby and HopeYouRise:** engine/application rules and orchestration move to Reaper where supported; rendering, physics, OS and platform ABI interfaces remain explicit until parity.
- **SAM, Kungen, DIND, Noi and Builder-UPT:** domain policy, deterministic transforms, validation and automation move to Reaper; native GUI/media/build host boundaries remain versioned adapters until qualified.

These are repository ownership boundaries, not permission to keep arbitrary second-language business logic indefinitely. Any retained native implementation must have a narrow interface, a named owner, a replacement/qualification gate and tests.

## 3. What must not be translated mechanically

The following are not executable source-language candidates merely because they are files:

- JSON/YAML/TOML manifests, schemas, lockfiles, package metadata and GitHub Actions workflow definitions;
- Markdown, LaTeX, mathematical proofs, books and research records;
- HTML/CSS/QSS/SVG and design assets;
- images, audio, video, sample packs, binary fixtures and generated artifacts;
- third-party/vendor sources and their notices/licenses.

Embedded executable shell, PowerShell, JavaScript or other code inside a declarative workflow/configuration file is separate migration scope. GitHub Actions itself still requires workflow definitions in YAML; a `.rpr` file is code invoked by a workflow, not a replacement for the workflow definition.

Do not rewrite generated or vendored code as if it were first-party. Record provenance and licensing before deciding whether a file is in scope.

## 4. Current Reaper qualification boundary

The Reaper compiler documentation describes the current end-to-end compiler as an experimental, bounded vertical slice. It connects the lexer/parser, typed representation, IR verification/optimization and VM/native emission for a limited language subset. The documented boundary still includes unsupported or incomplete features such as general aggregates and aggregate ABI lowering, broad host effects, full native object generation/linking/loading and general cross-target ABI coverage. The C17/native path still relies on host build tools for parts of executable production.

Consequently, the existence of a `.rpr` file, syntax fixture, partial backend or C ABI bridge is not proof that an arbitrary application or kernel module can be migrated and run natively on Reaper. Feature status must be established from executable conformance evidence on the actual target path.

The authoritative capability references are:

- `docs/COMPILER_PIPELINE_V1.md`
- `docs/REAPER_ONLY_SOURCE_MIGRATION_V1.md`
- `docs/FOREIGN_SOURCE_FILE_MIGRATION_V1.md`
- `migration/legacy_retirement_gate.rpr`
- `docs/ECOSYSTEM_REAPER_MIGRATION_V1.md` (historical baseline; refresh its scope when its contents are revised)

## 5. Required migration procedure

Each component is migrated as a behavior-preserving vertical slice, not as a file-extension rewrite:

1. **Inventory and ownership.** Identify first-party source, tests, examples, build tools, platform adapters, generated files and vendor sources. Capture entry points, consumers, dependencies and side effects.
2. **Behavior contract.** Specify input/output, errors, ordering, numerical tolerances, determinism, resource limits, persistence, protocol and security behavior.
3. **Reaper implementation.** Add idiomatic `.rpr` modules and public versioned contracts. Host effects must be explicit; do not rely on ambient OS access.
4. **Conformance and differential testing.** Run positive, negative, malformed, boundary, randomized/golden and deterministic replay vectors against both old and new implementations. Compare observable behavior, not merely parser acceptance.
5. **Connection migration.** Update imports, module/package graphs, CLI/GUI entry points, service wiring, data flow, IPC/API adapters, build rules, deployment and documentation. Verify every consumer and producer at the interface.
6. **Platform integration.** Build and exercise the actual host/target combinations, including ABI layouts, calling conventions, ownership, alignment, buffer lifetime, file formats, timing and privilege boundaries.
7. **Clean-host and dependency proof.** Build and run with the retired language runtime/compiler absent wherever the replacement is intended to be self-contained. Pin bootstrap/compiler artifacts and record their hashes.
8. **Retirement.** Delete a legacy implementation only after all gates in `migration/legacy_retirement_gate.rpr` pass and a reviewer approves the evidence record.

Every component receipt must identify the source commit and paths, Reaper replacement paths, compiler/runtime feature requirements, adapters, compatibility results, conformance vectors, CI runs, dependency audit and rollback method.

## 6. Cross-repository connection contract

The fleet is connected through explicit, versioned contracts—not by copying code or creating hidden runtime dependencies.

- Every adapter declares owner, contract/schema version, input/output types, error mapping, effects/capabilities, resource bounds and compatibility policy.
- Every provider publishes a deterministic smoke/conformance fixture; every consumer runs it against the same pinned contract.
- Shared Reaper modules are versioned and consumed through a controlled dependency graph. No consumer silently imports another repository's working tree or an unpinned branch.
- Native interfaces retain stable ABI symbols/layouts until consumers are switched and compatibility evidence is recorded.
- Data migrations are versioned and reversible; serialization formats are not rewritten merely because a program's source language changes.
- A cross-repository CI matrix verifies provider and consumer sides, supported platforms and clean-checkout build behavior.

## 7. Retirement gate

A previous implementation remains in place unless **all** of these are true:

- source inventory and ownership are complete;
- the Reaper replacement covers the full required behavior;
- positive, negative, boundary and regression tests pass;
- differential behavior and public API compatibility are demonstrated;
- ABI, protocol, persistence and file-format compatibility is proven;
- platform, security, performance and resource-limit checks pass;
- clean-host builds no longer require the old language runtime/compiler;
- dependency/license audit is clear;
- rollback/recovery is documented;
- the owning reviewer approves the migration evidence.

The retirement policy is a guard, not a mass-delete tool. A missing test, unsupported compiler feature or missing approval blocks deletion.

## 8. Current completion statement

This plan and the v2 scope manifest establish an up-to-date 13-repository inventory snapshot and common migration/connection contract. They do **not** claim that all foreign-language files have already been converted, that all Reaper ports are production-ready, or that any legacy language has been retired.

The historical v1 policy's nine-repository counts (4,275 source/DSL candidates; 1,094 Reaper-profile files; 3,181 legacy candidates) belong to its 2026-12-11 snapshot and counting method. They are retained as history and must not be presented as the current 13-repository inventory.

No direct write to `main`, mass rename, deletion of old code or replacement of native platform boundaries is part of this change.
