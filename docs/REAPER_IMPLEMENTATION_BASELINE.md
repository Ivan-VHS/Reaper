> **Authority:** This document preserves a time-bounded component baseline and evidence pointers. It is not a priority roadmap. Portfolio priority and current task status are governed only by the [sovereign roadmap](SOVEREIGN-ROADMAP.md); revalidate this snapshot against the current commit and CI.

# Reaper Implementation Baseline — Evidence Snapshot

**Snapshot date:** 2026-11-27 · **Revalidation required:** this table is not a live build status  
**Authority:** source code, tests, build configuration and required CI checks.  
**Product boundary:** Reaper is an executable Python reference language and local developer workbench with a partial native C17 track. It is not currently a complete native compiler, kernel runtime or unrestricted hardware execution environment.

## Status vocabulary

| State | Meaning | Exit evidence |
|---|---|---|
| Delivered | The scoped behavior exists in source and its regression checks pass | Source path, test and green required CI context |
| Partial | A bounded subset exists, but the broader capability is incomplete | Exact implemented subset, explicit exclusions and next acceptance test |
| Planned | No production implementation exists yet | Owner/dependency, security model, design decision and executable acceptance criteria |
| Not applicable | The product has no such runtime surface | Rationale and product boundary; no empty placeholder feature |

Never move a row to Delivered because a registry, design, README, schema or generated scaffold exists.

## Current baseline

| Track | Current state | Main evidence |
|---|---|---|
| Python language | Delivered compatibility baseline: lexer, parser, interpreter, modules, CLI and REPL | `reaper/`, `tests/` |
| Neural learning v1 | Partial first-party offline CPU engine: autodiff, eight model families, supervised/self-supervised/unsupervised training and JSON checkpoints | `reaper/neural.py`, `tests/test_neural.py`, `docs/NEURAL_FRAMEWORKS_V1.md`; no GPU/native/`.rpr`/Studio parity |
| Resource controls | Delivered reference-runtime quotas and explicit audit/effect boundaries | Runtime source and quota/security regression tests |
| MAZA live foundations | Partial: local `.rpr` attachment, hot-refresh and foreground supervisor are implemented in the reference runtime/VM; native AOT excluded; pending required CI evidence | `reaper/maza.py`, `tests/test_maza.py`, `docs/MAZA.md` |
| Static analysis | Partial conservative type and call diagnostics | `reaper --check`, Studio and LSP tests |
| Studio | Delivered Windows editor/debugger foundation | `reaper_desktop.py`, desktop workflow |
| LSP/DAP | Delivered stdio protocol subsets with documented limits | Protocol modules and protocol tests |
| NOO TAH | Process-isolated Node.js integration through the installed upstream Node runtime | NOO TAH implementation and compatibility workflow |
| Native C17 | Partial lexer/parser/AST/checked-i64 IR/limited lowering | `src/`, `include/`, `tests/`, native C workflow |
| Native MMIO | Descriptor validation and callback contract only | Native headers, source and negative tests |
| Processor Kernel v1 | Partial Reaper control-plane model: lifecycle, cooperative scheduler, deterministic trace, pulse, version/target contracts, graph and table export | `selfhost/kernel_*.rpr`, `examples/processor_kernel.rpr`, `docs/PROCESSOR_KERNEL_V1.md`; native/SMP/privileged gates remain open |
| Jora factory | Deterministic request validation, catalogue/composition and scaffold generation | `docs/JORA_APPLICATION_FACTORY.md`, CLI tests; generated packs remain non-installable |
| Rivet assembly | Partial Reaper-native dependency and contract planner for frameworks/multitools | `rivet/engine.rpr`, `rivet/catalog.rpr`, `examples/rivet/`; no source emitter or package backend |
| Federation | Versioned metadata/adapters for OPlague, VentuSample and optional Pytyliki ABI | Federation manifests and integration tests |
| МОСТ | Stable `.most` profile; 102 exact aliases (39 reference-runtime, 63 reserved), Unicode identifiers | `docs/MOST_IMPLEMENTATION_STATUS.md`, registry validator |
| KA | Stable `.ka` profile; 108 exact Ukrainian aliases (51 reference-runtime, 57 reserved), Unicode identifiers | `docs/KA_UKRAINIAN_CODING_PROFILE_V1.md`, syntax/profile conformance tests |
| Framework programme | 330 Reaper `.rpr` modules: 5 in batch 01 and 325 indexed modules across domains 02–66 | `reaper/frameworks/`, `framework-index.v1.json`, `tests/test_framework_programme.py`; feature branch CI pending |

## Workstreams and acceptance gates

### R1 — Preserve reference-runtime correctness

**Status: Delivered baseline; continuous maintenance.**

- Keep parsing, tree-walk execution and VM execution behaviorally aligned.
- Preserve bounded source size, token counts, execution steps, call depth, collection/text/heap growth and open handles.
- Make host effects explicit, capability-gated and auditable.
- Add regression tests for every language semantic or quota change.

**Acceptance:** Python 3.10, 3.11 and 3.12 CI pass; reference/VM parity tests pass; examples validate; no test bypasses a runtime quota.

### R2 — Complete the language contract before expanding syntax

**Status: Partial.**

- Maintain one normative grammar and specify evaluation order, scope, mutability, errors and module resolution.
- Define source locations and diagnostic stability for Unicode, CRLF and multi-file inputs.
- Extend type analysis only where sound conservative inference is possible; unknown must remain unknown rather than guessed.
- Specify serialization and compatibility for the AST/IR.
- Scenario Flow v1 is implemented in the reference frontend/runtime: `scenario` declarations share `craft` call semantics, `reg` is a scoped numeric binding, `continue` unwinds lexical scopes, and `...` / `..` create bounded inclusive integer ranges. The native C17 track remains outside this feature claim until it has matching parser, lowering and parity fixtures.
- SEAM Core v1 is a Reaper-source standard-library module for versioned state/revision transitions, immutable root identity, module-contract and bridge checks, explicit effect preflight, structural checkpoints and bounded event folding. It is reference-runtime-only; checkpoints are not cryptographically authenticated and effect grants are not host-enforced by the library.
- RFS-01 BlockPulse is implemented as a deterministic Reaper-source model: bounded spatial nodes and links, pressure reinforcement, structural gate-key matching, source-truth signal filtering, phase thresholds, immutable-root pulse validation, late-join synchronization and tension balancing. It performs no physical/network effects; native C17 and self-hosted parity remain incomplete.
- AFFECT v1 is an importable Reaper-source expressive-state module with validated versioned state/modifier records, bounded transforms, regulation, sensitivity tuning, interpolation, explicit stimulus response and derived expression metadata. It does not infer human emotions or diagnose people; native C17 and VM parity remain unimplemented.

**Acceptance:** grammar fixtures, parser negative cases, stable diagnostics, tree-walk/VM conformance cases and migration notes pass on all supported Python versions. Scenario Flow v1 additionally requires inclusive-range bounds, loop-scope unwinding and register type/runtime rejection fixtures. SEAM additionally requires its Reaper-source conformance fixture to execute from the existing reference-runtime harness, covering state revision/root invariants, bridge compatibility, effect denial and event-folding bounds. RFS-01 additionally requires its fixture to validate malformed node/link records, pressure bounds, key mismatch, signal filtering, root preservation, synchronization limits and deterministic tension updates.

### R3 — Native C17 compiler track

**Status: Partial; native backend and self-hosting are not delivered.**

1. Freeze a versioned native IR contract and verify all node kinds, operands, control-flow targets, definitions, types and call arities.
2. Complete deterministic symbol resolution and module/import validation.
3. Implement lowering for the explicitly supported language subset, with checked overflow and defined error behavior.
4. Build one host-native executable path with a documented ABI and no implicit dynamic loading.
5. Add reference-runtime/native parity fixtures for every supported construct.
6. Add reproducible builds, sanitizers and target-specific CI before expanding the language subset.

**Acceptance:** a declared subset compiles and runs from source to native executable; each fixture produces the same observable result/error as the reference runtime; malformed IR is rejected before code generation. Full-language parity remains Partial until every normative language construct is covered.

### R4 — Native runtime, memory and host effects

**Status: Partial for capability contracts and bounded validators; execution adapters remain Planned.**

- The approved downstream DAK integration is tracked as a separate host-call contract in `docs/DAK_SYSTEM_SERVICE_CONTRACTS.md` and `language/dak_system_services.v1.json`. The manifest is contract-only; it does not make Reaper or DAK operations callable.
- Keep kernel/HAL primitives, user-mode service orchestration, compute runtimes and build tools in separate ownership and privilege domains.

- Define allocator ownership, lifetime, overflow, failure and cleanup semantics before implementing memory arenas.
- Maintain the versioned system-runtime operation registry and preflight authorization contract; do not mark registry entries as executable handlers.
- Extend only bounded, host-independent validators in the native core; keep process, power, device, firmware mutation, NPU, ONNX, HE, container, hypervisor and package effects behind explicit adapters.
- Define a stable host-call ABI and explicit capability/effect declarations.
- Keep MMIO behind a separate opt-in privileged adapter; the normal interpreter/compiler must not map physical addresses.
- Require exact device/architecture/ABI identity and independent package/signature verification in any future driver-facing service.

**Acceptance:** sanitizer-backed ownership tests, fault-injection, host-effect denial tests, ABI compatibility tests and a dedicated hardware/emulator gate. Adapter-backed operation tests must run in a controlled host or DAK test environment. Reference-runtime tests alone do not qualify native memory or hardware behavior.

### R5 — Studio and language services

**Status: Partial-to-delivered subsets.**

- Maintain editor/LSP/DAP feature parity with the documented support matrix.
- Keep protocol handlers bounded, cancellation-aware and isolated from UI blocking.
- Expose unsupported operations explicitly instead of returning invented diagnostics or fake debugger state.
- Add Unicode/UTF-16 position tests, malformed JSON-RPC cases, cancellation tests and project-scale latency baselines.

**Acceptance:** stdio protocol tests, Windows GUI smoke test, keyboard/accessibility checks and reproducible responsiveness measurements pass.

### R6 — Jora factory and product generation

**Status: Scaffold generation delivered; application packs remain specification-only.**

- Preserve independent generated application names; the platform brand is not inserted into product names.
- Keep request, dependency graph and generated paths deterministic and validated.
- Treat generated editors/translators/audio products as non-installable scaffolds until their actual feature implementations, storage, UI, tests and package metadata exist.
- Add a separate runtime target only after a compiler/backend and conformance tests exist.

**Acceptance:** deterministic output comparison, path/symlink rejection, dependency-cycle rejection, generated-project static checks and explicit non-installable maturity metadata.

### R7 — Federation and compatibility

**Status: Metadata adapters delivered; deeper runtime integrations are Partial or Planned.**

- Pin peer interfaces to versioned manifests and explicit trust boundaries.
- Treat incoming manifests, binaries, media and reports as untrusted bounded data.
- Keep OPlague inspection read-only, VentuSample DSP offline, and Pytyliki ABI loading explicitly selected by the caller.
- MAZA provides live attachment of explicitly selected local Reaper `.rpr` foundations, with source fingerprints, last-known-good export retention and a foreground supervisor. Other languages and external projects still join through dedicated versioned adapters; MAZA does not turn arbitrary peer binaries into Reaper modules.
- Add schema compatibility, negative fixtures and cross-project contract tests for every interface change.

**Acceptance:** all federation schemas validate; version mismatch and malformed payloads fail closed; optional peers can be absent without breaking the core language runtime. MAZA tree-walk/VM parity, failed-update recovery, graph scanning, detach semantics and supervisor lifecycle pass regression tests and required CI.

### R8 — Release and maintenance

**Status: Local package/build workflows exist; native compiler release maturity follows R3.**

- Build from a reviewed tag and exact commit.
- Record compiler/toolchain versions, source revision, artifact hashes and test evidence.
- Publish through a protected, human-reviewed release boundary.
- Preserve a rollback path to a previous known-good package.

**Acceptance:** reproducible archive inventory, verified checksums, passing required CI for the tagged commit and a maintainer-approved release.

### R9 — Rivet framework and multitool assembly

**Status: Partial planning increment; project generation, executable module assembly and packaging are not implemented.**

- Keep the catalogue and composition engine in Reaper source.
- Resolve dependencies deterministically; reject cycles, unknown modules, conflicts, missing capabilities and incompatible product profiles.
- Keep generated product identity independent from the factory name.
- Collect required permissions without granting them; keep registry resolution local/offline by default.
- Do not report a framework or multitool as built until source generation, module conformance, resource tests, provenance and package integrity gates pass.

**Acceptance:** Reaper-native examples and negative planner fixtures pass; graph order is deterministic; permissions remain ungranted; current output remains `plan_only` until the source-emission and package ABIs are implemented.

### R10 — Neural learning and local training

**Status: Partial; Python CPU reference engine only.**

- Keep all model execution and training local by default; do not add hosted AI calls, model downloads or implicit data collection.
- Preserve deterministic tests, explicit training datasets, bounded input dimensions and non-executable JSON checkpoints.
- Keep native C17/GPU kernels, `.rpr` syntax, Studio controls and VM parity as separate gated deliverables; do not infer them from the Python API.

**Acceptance:** `python -m unittest discover -s tests -p 'test_neural.py' -v` and `python -m reaper.neural self-test` pass on supported Python versions; malformed dimensions/checkpoints fail closed; broader backend status remains Partial until independently qualified.

### R11 — Neural AutoTeacher and model-stack supervision

**Status: Partial; Python reference supervisor is implemented.**

- Diagnose explicit datasets, enforce row/feature/tensor-value and training-step budgets, and report constant or badly scaled features.
- Route each v1 model to its valid learning mode: supervised, self-supervised reconstruction or unsupervised competitive learning.
- Use explicit task selection for regression versus classification, deterministic holdout validation, early stopping and optional atomic JSON checkpoints.
- Keep dataset content out of checkpoint metadata; persist a fingerprint and metrics only.
- Keep optimizer-state resume, adaptive hyperparameter search, streaming data loaders, GPU/native execution, Reaper source syntax and Studio controls as future separately tested gates.

**Acceptance:** python -m unittest discover -s tests -p 'test_neural_teacher.py' -v and python -m reaper.neural_teacher self-test must pass; the self-test must train all eight model families; resource-limit and malformed-data tests must pass. Broader backend maturity remains Partial until independently qualified.

## Not a Reaper workstream

A public hosted API, cloud deployment and production hosted control plane are not current Reaper product targets. Kernel drivers, privileged device services and production system orchestration are downstream DAK responsibilities under an explicitly approved integration contract; they are not implicit features of the default Reaper runtime.

## Change protocol

For each capability change, update together: owning source, regression tests, feature matrix, relevant architecture/contract page, documentation index and CI. Record the exact acceptance command and CI run. Keep Partial/Planned status when any required gate is missing.

## RForge framework collection

**Status: Source present; runtime verification pending.**

- Twenty independently importable Reaper modules implement ten mirrored product pairs; `frameworks/rforge/all.rpr` provides an aggregate import, lookup and pair-inventory surface.
- Each module has a versioned identity, explicit public API and domain invariants.
- The 84-assertion smoke suite is a Reaper `.rpr` program and is wired into CI.
- Current native AOT cannot compile module imports/exports or collection values, so the collection currently targets the reference runtime.
- SaaS hosting, Unreal integration, network tunnels, privileged system controls and native loading remain contract boundaries; no hosted service, Unreal plugin, tunnel transport, driver or privileged executor is claimed.

Evidence: [framework collection](../frameworks/rforge/README.md), [machine-readable catalogue](../examples/rforge/frameworks.v1.json), [smoke suite](../tests/rforge/frameworks_smoke.rpr).


## 2026-12-09 — candidate implementation sync (not yet accepted)

- PR [#718](https://github.com/Ivan-VHS/Reaper/pull/718) validates the derived base/remainder fields in a partition plan before calculating any range.
- Corrupt plans are rejected without modifying caller output parameters; tests cover altered base and remainder values.
- **Status:** implementation is on the review branch. Native AOT, module import/export, dynamic collection values and the other explicitly documented runtime boundaries remain unchanged. Do not promote the broader native milestone based on this bounded fix.
