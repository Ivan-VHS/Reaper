# VHS Ecosystem 2035 — Reaper Project Profile

**Profile:** `vhs-ecosystem.reaper.v1`  
**Revision:** 2026-12-01  
**Status:** repository-specific architecture profile; not a completion certificate  
**Owner:** Reaper  
**Canonical project:** [Ivan-VHS/Reaper](https://github.com/Ivan-VHS/Reaper)

## 1. Mission and ownership

Reaper is the **language, compiler-semantics and engineering-policy authority** of the VHS ecosystem. It owns the meaning of source programs and the deterministic plans built from them. It may coordinate native capabilities supplied by peer repositories, but it must not absorb their hardware or product responsibilities.

The target ownership is:

- **Reaper:** language grammar and semantics, canonical typed IR, source spans and source maps, bytecode/VM semantics, diagnostics, modules, effects, compiler and developer-tool behavior, deterministic orchestration and domain policy.
- **Pytyliki:** native C11 processor, memory, numerical, benchmark, low-level hardware and bounded DSP primitives. Reaper consumes these through explicit, versioned contracts.
- **Other peers:** retain their own product and platform domains. A federation edge does not transfer source ownership or runtime authority.

The proposed `IVhsCore` should therefore be treated as a **logical compatibility profile**, not a mandatory monolithic runtime object or identical implementation in every executable. Shared behavior belongs in versioned schemas, stable IDs and conformance fixtures. Each project implements only the adapters relevant to its domain.

## 2. Ten ecosystem domains mapped to Reaper

| VHS domain | Reaper role | Current evidence / boundary |
|---|---|---|
| 1. Common Core | **Contract owner** for language-facing metadata, diagnostics, module identity and explicit adapters | `project-contract.json`, versioned module manifests, source spans, diagnostics and plugin registry exist. A universal config loader, structured logger, signer, package manager and updater are not claimed. |
| 2. AI Core | **Policy and language-tooling consumer** | Neural/model contracts can describe bounded model use and admission policy. Hosted inference, autonomous code mutation and universal AST generation are not mandatory runtime features. |
| 3. DSP Framework | **Orchestrator / semantic client** | Reaper may express deterministic audio or signal workflows; sample-level DSP kernels belong to Pytyliki or a dedicated audio peer. Reaper does not claim a complete FFT/effects/synth engine. |
| 4. Driver Platform | **Evidence consumer** | Reaper validates versioned hardware evidence such as `pytyliki.platform-evidence.v1`. It does not install drivers, write registers or control firmware. |
| 5. Embedded Studio | **Workflow and contract owner** | Reaper can describe targets, build intent and validation plans. The existing embedded workbench uses user-installed toolchains; physical flashing and live hardware debugging are not claimed. |
| 6. VHS Language | **Primary owner** | `.rpr` grammar, semantics, canonical IR, VM behavior, diagnostics, modules, effects and the language ABI are Reaper responsibilities. Python reference and partial native tracks remain separate maturity levels until parity gates pass. |
| 7. VHS OS | **Boundary client, not OS owner** | Reaper can define explicit host-call and service contracts. Kernel scheduling, memory management, driver isolation and privileged execution belong to the OS project. |
| 8. Mathematics Engine | **Typed contract and plan owner** | Reaper owns mathematical types, domain contracts and bounded call plans. Native numerical kernels and measured hardware execution remain peer capabilities; a valid plan is not proof that a kernel ran. |
| 9. Repository Intelligence | **Policy and integration owner** | Repository contracts, static analysis, quality gates, evidence maps and release planning fit Reaper's deterministic tooling domain. AI-generated findings remain proposals until verified. |
| 10. Meta Platform | **Federation coordinator, not central runtime** | Reaper consumes and publishes versioned peer contracts. OCTA-8 and other explicit interfaces remain decentralized; no always-on global bus, identity server or knowledge graph is implied. |

## 3. Common Core: Reaper-specific interpretation

The common core is a set of compatible contracts, not a demand that Reaper duplicate every service from every peer.

| Concern | Reaper implementation rule | Maturity boundary |
|---|---|---|
| Configuration | Keep compiler, project, target and workspace configuration explicit and schema-versioned. Do not embed hidden conditional execution in source configuration. | Existing project/module configuration is not yet one ecosystem-wide VHS Config implementation. |
| Logging and tracing | Preserve stable diagnostic codes, source spans, causal context and bounded local measurements. Add a cross-process `trace_id` only through a versioned envelope. | A complete structured logger and central collector are not claimed. |
| Metadata | Keep project identity, source/build revision, target ABI and dependency declarations machine-readable. | Metadata inventory is not a signed binary attestation. |
| Cryptography | Verify signatures only where a concrete signed-artifact contract exists. Keep hashes, checksums and signatures distinct. | GDX CRC-32 detects accidental corruption; it is not authenticity or signature verification. |
| Plugins | Retain the current built-in registry and explicit dispatch model. Any future external plugin needs a versioned ABI, capability manifest, trust decision and isolation boundary. | Built-in plugins do not imply arbitrary dynamic loading or a sandbox. |
| Packages and modules | Preserve versioned imports, dependency graphs, cycle checks and deterministic resolution. | A complete package manager, atomic multi-package transaction and rollback updater are future work. |
| Telemetry | Prefer local, bounded and user-controlled measurements. Hardware evidence must preserve source and uncertainty. | No silent upload or mandatory remote telemetry. |
| Updates | Treat compiler/runtime updates as verified release artifacts with ABI compatibility checks and rollback planning. | No universal background updater is implemented by this profile. |
| Documentation | Link normative specifications to executable examples and tests; state which runtime actually executes each example. | A documentation index is not proof of living documentation generation. |

## 4. Language and execution invariants

Every Reaper-facing feature must preserve these invariants:

1. One canonical semantic model sits behind selectable surface syntax profiles; aliases must not fork semantics.
2. Source locations retain byte-exact provenance through tokens, AST, IR and diagnostics. Unicode character offsets and UTF-8 byte offsets must not be conflated.
3. IR and ABI records are versioned, bounded and validated before use. Host structure layout must never become an implicit wire format.
4. Effects remain explicit. Filesystem, process, shell, network, clock, native-library and hardware operations are not ambient expression behavior.
5. Resource limits, cancellation and failure paths are deterministic. A cooperative quota is not represented as OS-enforced isolation.
6. Native compiler, reference runtime, VM and self-hosting maturity are reported separately. A passing reference test does not prove native parity.

## 5. Reaper ↔ Pytyliki boundary

| Interface family | Reaper responsibility | Pytyliki responsibility |
|---|---|---|
| `pytyliki.c-abi.v1` | Load only an explicitly selected trusted ABI-compatible library; pass caller-owned buffers; validate returned status and bounds. | Publish stable C11 entry points, fixed-width records and ABI/version checks. |
| Platform evidence | Validate schema, provenance, units, event identity and sequence rules; preserve unknown attribution. | Produce read-only observations with source identity, digest and measurement quality. |
| Processor and memory evidence | Build deterministic policies and reports from supplied measurements. | Discover and measure hardware within declared bounds; keep workload and environment provenance. |
| GodRa / GDX source exchange | Own canonical Reaper-side language semantics and map supported constructs into Reaper IR. | Validate the shared source corpus and map supported numeric/model constructs to native domain APIs. |
| Mathematical kernels | Own typed problem contracts, units, preconditions and call-plan semantics. | Own native kernel implementation and numerical/error behavior where a C11 kernel is actually delivered. |

A checksum-valid payload is not automatically authentic. A schema-valid report is not proof of a hardware event. A planned cross-repository adapter is not an implemented runtime dependency. Reciprocal conformance is complete only when both repositories run the same positive and negative fixtures in CI.

## 6. AI, DSP, hardware and OS boundaries

- AI may explain, classify or propose changes, but accepted source changes must be reviewable patches with deterministic tests. No model may silently rewrite a project or grant itself capabilities.
- DSP graph policy may live in Reaper; real-time sample processing, allocation behavior, latency guarantees and hardware-specific kernels must be owned and tested by the native audio provider.
- Hardware inputs are evidence, not authority. A Reaper policy cannot turn a read-only observation into permission to write firmware, registers, clocks or voltages.
- Reaper is not an operating system. Scheduler, process isolation, virtual memory, driver lifecycle and privilege enforcement require an OS implementation and cannot be simulated by language-level policy records.

## 7. Delivery order

1. **Freeze contracts:** grammar, evaluation, types, source maps, canonical IR, diagnostics, effects, modules and ABI.
2. **Prove parity:** golden tokens/AST/Span/IR/bytecode, negative fixtures, limits and failure behavior across the reference and native tracks.
3. **Qualify peer adapters:** ABI version, fixed-width layouts, caller ownership, bounds, provenance and explicit opt-in.
4. **Advance self-hosting:** stage-based reproducibility before retiring any compatibility implementation.
5. **Automate evidence:** each capability change updates the project contract, tests, documentation and CI path filters in the same reviewable change.

## 8. VHS Gatekeeper for Reaper changes

For every proposal, record which of the ten questions it improves: delivery speed, maintainability, modularity, reproducibility, security, output quality, technical-debt reduction, documentation, automation and ecosystem coherence.

Accept a change when it has at least one concrete positive outcome, does not violate a hard ownership or safety boundary, and includes evidence proportional to its risk. Cross-repository coupling is not a virtue by itself: prefer a stable contract over a new runtime dependency. Reject features that only add names, duplicate peer capabilities or claim behavior without source and tests.

## 9. Explicit non-goals

This profile does not add a universal cloud AI service, telemetry collector, identity provider, package registry, updater, message bus, driver installer, firmware flasher, DSP engine or OS kernel to Reaper. Such work requires a separately scoped owner, contract, threat model and implementation evidence.

**Completion rule:** update `project-contract.json` and the relevant evidence references whenever the implementation changes. This profile describes ownership and gates; it does not upgrade a capability's maturity by declaration.
