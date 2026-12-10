# Original Function Fabric — Cross-Repository Replacement Program

**Status:** Phase 0 registry and architecture baseline  
**Scope:** Ivan-VHS repositories visible during the initial audit  
**Registry version:** 1  
**Important:** this document records verified entry points and replacement targets. It does not claim that every replacement is implemented.

## Mission

Replace borrowed *product-level functionality* with independently designed implementations owned by the projects. Each replacement must have its own source, public contract, tests, diagnostics, performance evidence and lifecycle.

The goal is not to rename a dependency, wrap it with another API, or copy its implementation. A replacement is first-party only when the algorithm, data model and implementation are independently maintained.

## What counts as a borrowing

Every external or cross-project function must be classified as one of:

1. **Runtime dependency** — code required while the application executes.
2. **Build dependency** — compiler, build system, packager, code generator or linker.
3. **Test/development dependency** — formatter, linter, test runner, sanitizer or analysis tool.
4. **Platform contract** — OS API, hardware register contract, ABI, firmware table or device protocol.
5. **Interoperability format/protocol** — a standard deliberately implemented for compatibility.
6. **First-party shared component** — code owned by another Ivan-VHS repository. This is internal coupling, not an external borrowing, and must be governed by a versioned contract.

Do not treat categories 4 and 5 as ordinary libraries. A proprietary implementation may replace internal logic, but external compatibility still requires the documented ABI, protocol or format.

## Initial repository inventory

This is a baseline, not a complete source-level dependency audit.

| Repository | Verified implementation surfaces | Borrowed / shared entry points observed | First-party replacement direction |
|---|---|---|---|
| Reaper | Python reference runtime; partial C17 compiler/backend; native libraries | Python packaging/runtime surface; CMake build system; host OS ABI | Reaper Native Runtime (RNR), FlowIR, bytecode engine, native host adapters |
| Pytyliki | C11 core and CLI; Tk desktop frontend | Python/Tkinter desktop surface and PyInstaller packaging; optional Reaper bridge | Pytyliki Workbench Host (PWH), native Win32 frontend, first-party packager |
| OPlague | Python workbench; Rust core/hardware crates; Slint desktop | Slint 1.19 and slint-build; Windows PnP and Authenticode platform contracts | OPL View Runtime (OVR), OPL device model and bounded package-inspection core |
| VentuSample | C11 DSP; C++20 generation core; Qt desktop target | Qt 6; internal compatibility source under src/compat/pytyliki-dsp; optional Reaper integration | Ventu Native Surface (VNS), Ventu DSP Kernel (VDK), versioned Reaper bridge |
| DAK | C11 foundation/kernel targets; browser/PWA shell | Node.js test host; browser APIs; UEFI/BIOS, CPU and device standards | DAK Native Surface (DNS), DAK Driver Model (DDM), DAK capability and service contracts |
| Kaskad | Python exact reference package; C11 native search/function-access tools | Python reference implementation; CMake build system | K3 Exact Kernel (K3K) in C11, with Python retained only as a differential oracle until parity |
| Ynifed | Python archive and proof prototype; C11 YNI parser/validator | Optional z3-solver >=4.13; SQLite-backed archive; Python package surface | Ynifed Proof Core (YPC), YNI native archive and deterministic decision store |
| MEMENTO | Native C11 RIFT API; Qt 6 desktop; Python/Reaper integration examples | Qt 6; SQLite archive; Reaper installed as a first-party language dependency | RIFT Store Engine (RSE), MORA host surface; versioned Reaper adapter |
| SAM | Reaper policy; multi-language policy adapters; queue planning and GitHub adapter | GitHub CLI, jq, PostgreSQL, language toolchains and hosted GitHub APIs | SAM Policy Kernel (SPK), native queue planner, provider-neutral SCM adapter |

### Important distinctions

- The Reaper-to-Pytyliki, Reaper-to-VentuSample and Reaper-to-MEMENTO connections are **first-party integration points**. They should be versioned and tested, not removed merely to satisfy a blanket “no dependencies” rule.
- CMake, compilers, linkers and language toolchains are build infrastructure. Replacing them is a separate compiler/build-system programme, not a prerequisite for first-party runtime logic.
- Windows PnP, Authenticode, UEFI, PCI/PCIe, USB, NVMe, ACPI, ELF, PE, MIDI and WAV are externally defined contracts. Implement our own parsers, controllers and drivers against these contracts; do not invent incompatible formats where interoperability is required.
- Browser APIs, kernel syscalls and hardware instructions are authority boundaries. A user-space library cannot replace the OS kernel, browser engine or processor.
- Slint and Qt are UI frameworks, not single functions. Their replacement requires a first-party event loop, widget/layout model, accessibility, text/input, rendering and platform backends, then migration of each application surface.

## First-party function families

The following family names are proposed as internal ownership boundaries. They are not claims of completed functionality.

| Family | Owned implementation | Minimum function surface |
|---|---|---|
| RNR — Reaper Native Runtime | Reaper | value model, call frames, closures, module loader, exception propagation, concurrency contract, deterministic host interface |
| FlowIR / KORA | Reaper | typed graph, effect model, validation, optimization passes, lowering and conformance tests |
| DAK Driver Model | DAK | device identity, resource ownership, interrupt/DMA contracts, driver lifecycle, capability checks and recovery |
| DAK Async Ring | DAK | bounded submission/completion queues, cancellation, back-pressure, completion ordering and resource lifetime |
| DAK Guard VM | DAK | verified policy bytecode, bounded execution, hook contracts, capability-scoped access and fail-closed errors |
| DAK Module Runtime | DAK | module format, loader, import/export table, component boundary, memory isolation and host-call permissions |
| DAK Tensor Fabric | DAK + Reaper | tensor descriptors, shape/type checking, graph scheduling, CPU kernels, accelerator dispatch and deterministic fallback |
| VDK — Ventu DSP Kernel | VentuSample | PCM views, resampling, filters, envelopes, dynamics, spectral analysis, routing, deterministic randomization and render scheduling |
| K3K — Kaskad Exact Kernel | Kaskad | parsing, canonical form, exact arithmetic, comparison, conversion, serialization and bounded proof of finite operations |
| YPC — Ynifed Proof Core | Ynifed | contract normalization, expression lowering, bounded solver, counterexample extraction and explicit UNKNOWN results |
| RSE — RIFT Store Engine | MEMENTO | typed records, validation, revision control, atomic snapshots, append-only event log, recovery and deterministic projections |
| SPK — SAM Policy Kernel | SAM | eligibility decision, queue admission, idempotency, retry budget, dependency impact and audit evidence |
| OPL Core | OPlague | bounded parsers, device model, package inventory, normalized identifiers and evidence provenance |
| PWH — Pytyliki Workbench Host | Pytyliki | profile APIs, measurement orchestration, report serialization, native CLI/GUI bridge and reproducible packaging |

## Replacement rules

1. **No blind deletion.** Record every import, linked library, external command, protocol client and copied compatibility source before changing it.
2. **No superficial wrapper.** An adapter over Qt, Z3, SQLite or another provider does not count as a replacement for that provider.
3. **Clean implementation.** Derive behavior from documented contracts and independently authored tests; do not transplant third-party source or undocumented internals.
4. **Compatibility at the boundary.** Keep standard ABIs, file formats and network protocols where other systems rely on them.
5. **No unsafe claims.** A simulated DMA, MMIO, GPU or driver backend must be labelled as simulation until validated on physical hardware.
6. **Fail closed.** Unknown syntax, unsupported opcodes, invalid metadata, resource exhaustion and ambiguous proofs must return explicit errors.
7. **Measured parity.** Use golden vectors, differential tests, fuzzing, sanitizers, cross-platform builds and repeatable benchmarks.
8. **Traceable retirement.** A dependency is removed only after all call sites have migrated, tests pass without it, and the lockfile/build configuration no longer requires it.

## Phased implementation order

### Phase 0 — Inventory and contracts
- Enumerate manifests, imports, linked symbols, subprocess commands and cross-repository bridges.
- Classify each finding by runtime/build/test/platform/interoperability/first-party.
- Assign an owner, replacement module, API, risks and acceptance tests.
- Establish a baseline build and test result for every supported target.

### Phase 1 — High-leverage first-party foundations
- Reaper: native runtime and typed intermediate representation parity for a declared language subset.
- DAK: capability, resource, device and asynchronous-operation contracts.
- VentuSample: eliminate the compatibility-source dependency by moving required DSP behavior into Ventu-owned modules.
- MEMENTO/Kaskad/Ynifed: native storage and exact-operation contracts with independent tests.

### Phase 2 — Product-framework replacements
- Replace each Qt/Slint-dependent application surface only after the first-party window, event, layout, text, input, accessibility and rendering backends meet documented requirements.
- Replace Python/Tkinter workbench surfaces with native hosts only after command/API parity is measured.
- Introduce provider-neutral adapters for Git hosting and persistence.

### Phase 3 — Specialized compute and isolation
- Deliver DAK Tensor Fabric and verified policy/module runtimes in bounded subsets.
- Build Ynifed Proof Core incrementally; keep solver results tri-state (PROVEN / REFUTED / UNKNOWN).
- Implement DAK driver and virtualization paths against real hardware and firmware contracts; test simulations separately.

### Phase 4 — Retirement and proof
- Remove each dependency only when its replacement passes the same contract suite plus new edge-case, fuzz and performance tests.
- Publish a machine-readable migration report with dependency, replacement commit, test evidence and remaining limitations.

## Definition of done for one replacement

A replacement is complete only when all of the following are true:

- [ ] Public API and versioned data contract are documented.
- [ ] Implementation is original, owned and built from repository sources.
- [ ] No hidden runtime call to the replaced provider remains.
- [ ] Behavioral tests cover normal, boundary, malformed and resource-exhaustion cases.
- [ ] Differential tests exist where a trusted legacy implementation is available.
- [ ] Fuzzing or property tests cover parsers, serializers and complex inputs.
- [ ] Sanitizer and supported-platform builds pass.
- [ ] Performance is measured against a named workload, machine and compiler configuration.
- [ ] The dependency is removed from runtime manifests and release artifacts, or explicitly retained as an optional interoperability adapter.
- [ ] Limitations and hardware/platform requirements are documented.

## Current completion status

**Phase 0 is partially completed.** Recursive Git trees were captured for nine repositories on `main`: 8,959 tracked blobs in total, of which 4,188 match the source-language extension inventory. The machine-readable snapshot is `audit-reports/repository-tree-inventory.v1.json`. This is a file inventory, not a count of functions or third-party calls.

A first-party C11 candidate scanner is now present at `tools/original-audit/original_audit.c`, with fixture tests in `tools/original-audit/test_original_audit.sh` and a fleet workflow in `.github/workflows/original-functions-audit.yml`. The workflow is intended to clone the nine repositories, run the scanner and write JSONL candidate records and per-repository summaries under `audit-reports/latest/`.

The scanner is lexical and deliberately labels output as candidates. It does not parse all language grammars, resolve call graphs, fully parse all lockfile/transitive package formats, or prove a match is active. Its fixture suite is the first gate; the fleet Actions run must complete before the source-level report can be called generated and validated.

No runtime dependency has been removed and no complete product-level replacement is claimed. Replacement work begins only after real call sites, data contracts and release paths are reviewed. Each replacement must pass differential behavior tests, malformed-input and resource-limit tests, sanitizer/fuzz checks and named performance benchmarks.

The first bounded implementation slice has now been staged in Kaskad as draft PR [#315](https://github.com/Ivan-VHS/Kaskad/pull/315): a C11 native K3 integer kernel for canonical parsing/formatting, signed arbitrary-precision base-1000 values, arithmetic, residue/congruence, Euclidean division and bounded int64 coefficient normalization. It has conformance/boundary fixtures, strict warnings, a throughput harness and CI sanitizer configuration. It is **not yet CI-verified**, does not cover K3-PAD/RAW or JSON v1 codec parity, and does not replace the Python reference or switch production consumers.

The source inventory candidate register is captured in `audit-reports/verified-candidates.v1.json`. The first fleet scanner workflow is still pending; do not treat that record of confirmed samples as an exhaustive call inventory.

The next audit increments are: review the fleet scanner output; add language-specific semantic passes for missed manifests/imports/symbols; classify every candidate as runtime/build/test/platform/interoperability/first-party; then migrate one bounded API at a time.
