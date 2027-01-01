# Ecosystem Repository Integration v1

**Owner:** Reaper  
**Registry:** `.architecture/ecosystem-repository-registry.v1.json`  
**Schema:** `schemas/ecosystem-repository-registry.v1.schema.json`  
**Code standard:** [Ivan-VHS Code Style v1.1](IVAN_VHS_CODE_STYLE.md)

## Purpose

See the [portfolio alignment audit](ECOSYSTEM_ALIGNMENT_AUDIT_V1.md) for the inspected repository inventory, current integration maturity and remaining source-modernization work.


This document defines how the ten registered Ivan-VHS repository relationships share language policy, code quality and integration contracts without collapsing their separate products into one codebase. It sits above the narrower [Reaper Backend Federation v1](REAPER_BACKEND_FEDERATION_V1.md): the backend federation covers only repositories with a real backend or adapter relationship; this portfolio registry also records source-contract, CI-conformance and documentation-governance relationships.

## Authority and ownership

Reaper is the canonical owner of Reaper language semantics, compiler policy, shared typed domain contracts, effect and capability admission, and cross-domain orchestration. It is not the owner of every product's domain data or implementation.

| Repository | Reaper relationship | Local owner |
|---|---|---|
| Reaper | Canonical language and contract authority | Language semantics, compiler/runtime policy and federation |
| Pytyliki | Delegated native provider | Bounded native mechanisms, ABI and target-specific services |
| DAK | OS contract consumer | Duck OS kernel/user-space boundaries, IPC, VFS and storage |
| OPlague | Device-evidence adapter | Read-only device/package inspection and approved reversible local transactions |
| VentuSample | Audio-domain adapter | Offline DSP, rendering, presets and audio-domain behavior |
| Kaskad | Optional research support | Mathematical sources, definitions, proofs and claim status |
| Ynifed | Source-contract consumer | Decision archive, YNI manifests, provenance and read-only impact traces |
| MEMENTO | Source-contract consumer | RIFT state, lifecycle, persistence, undo and presentation |
| SAM | Policy conformance consumer | Merge gate, queue planning, decision receipts and GitHub auto-merge request |
| Kungen | Documentation governance only | Handbook, curriculum, source provenance and practice safety |

The machine-readable registry is authoritative for the portfolio's relationship type and maturity. The existing backend registry remains authoritative for the six backend-federation members. Do not silently add source-only or documentation-only repositories to the backend federation.

## One code standard, language-specific implementation

The normative cross-repository baseline is [Ivan-VHS Code Style v1.1](IVAN_VHS_CODE_STYLE.md). Each repository's `AGENTS.md`, `HUMAN_CODE_STYLE.md`, `PSYCHOPORTER_CODE_STYLE.md`, engineering standard or practitioner standard may add stricter domain-specific rules. A local refinement must not weaken correctness, safety, ABI compatibility, factual integrity or test evidence.

The standard requires readable idiomatic code, clear ownership, cohesive functions, explicit failures, bounded resources, versioned public contracts, deterministic behavior where required, regression tests and an honest report of what was actually verified. It does not authorize mass renaming, blanket formatting, generic frameworks without real consumers, or replacing one repository's language with another.

### Language and product boundaries

- **Reaper** owns new general product logic, shared policy semantics and cross-domain orchestration. Canonical Reaper source uses `.rpr` and the documented grammar; do not present unsupported syntax as compilable.
- **Pytyliki** owns bounded native mechanisms and target-specific work. The existing C11 core remains its actual native baseline until a replacement toolchain demonstrates parity.
- **DAK** owns Duck OS services and operating-system policy. Hardware, MMIO, DMA and IRQ operations require an OS-issued capability and a verified native adapter.
- **OPlague** keeps OPL and OPLAG declarative surfaces distinct and inspection read-only by default. Device evidence is not authorization to mutate a driver or device.
- **VentuSample** owns offline audio algorithms, graphs and rendering. Its existing C++20 implementation remains authoritative; new product functionality must not be implemented in Python. Real-time callbacks never inherit general control-plane I/O or blocking behavior.
- **Kaskad** remains mathematics-first. Reaper may support typed records and reproducible reports, but it cannot change axioms, proofs, theorem statements or epistemic status. No mandatory third-language tooling or runtime dependency is added.
- **Ynifed** owns decision-context records and YNI manifest semantics. Reaper owns its general language and source-level workflow contracts; the existing host-I/O compatibility adapter remains within its documented scope.
- **MEMENTO** owns RIFT domain behavior and local-first state. Reaper source contracts remain separate from the C++/Qt desktop and native implementation until an executable adapter is independently proven.
- **SAM** uses Reaper as its canonical readable policy source and CI conformance runtime. `contracts/merge_gate.v1.json` remains the machine-readable execution contract; the production GitHub actuator requests auto-merge and never bypasses host review/check policy.
- **Kungen** is a handbook, not a Reaper application. Apply the shared code standard to its scripts and technical assets while preserving its curriculum, provenance, editorial and training-safety rules. No artificial Reaper runtime dependency is allowed.

## Formatting and editor defaults

The portfolio uses a shared minimum editor baseline: UTF-8, LF line endings, final newline, two-space indentation for structured text and four-space indentation for Reaper/C-family/Python source; Go and Makefiles retain their tab-based conventions. `.editorconfig` describes editor behavior only. The repository's native formatter remains authoritative (for example, clang-format, Ruff, rustfmt, gofmt or the project-specific formatter). Platform-specific exceptions and established module conventions remain explicit. No repository-wide formatter pass is implied by this baseline.

## Integration maturity

Use the exact maturity labels from the registry:

- `canonical`: Reaper's own authority surface.
- `tested_path`: an existing adapter or contract path with repository-local evidence; this does not certify every listed capability.
- `optional_not_enabled`: a documented optional relationship that is not a required runtime dependency.
- `source_only`: Reaper source artifacts exist, but an executable runtime path is not claimed.
- `ci_conformance`: Reaper is used by CI/reference-runtime conformance, not necessarily by the production process.
- `documentation_only`: shared governance applies, but there is no Reaper runtime or backend integration.

A `.rpr` file, binding manifest, registry entry or layout-only workflow is not, by itself, evidence that the Reaper runtime executed the source. Promotion requires a pinned runtime/toolchain, an actual command in CI or a reproducible local test, relevant positive/negative/boundary fixtures, and recorded results.

## Required engineering workflow

1. Identify the owning repository and classify the primary workstream: Language Engineering, Hardware & Native Engineering, or Domain & Integration Engineering.
2. Read the local `AGENTS.md`, the applicable domain standard and the current Reaper contract before changing a shared boundary.
3. Preserve one owner per domain artifact. Add or update a versioned adapter rather than copying implementation logic between repositories.
4. Capture a baseline; change only the affected files; keep formatting separate from behavior changes.
5. Test malformed input, unsupported versions, denial paths, resource limits, cancellation and deterministic replay where those behaviors apply.
6. Validate each affected local adapter and the central registry. Run the repository's native build and tests where available.
7. Record exact commands and outcomes. Mark unrun tests and unimplemented paths honestly.
8. Submit focused pull requests. Do not self-approve, bypass required checks, force-push, or auto-merge a change merely because it was generated by automation.

## Completion criteria

Portfolio alignment is complete only when every repository has an explicit owner, an honest Reaper relationship, a link to the shared code standard, a local refinement where needed, and verification appropriate to its own stack. Backend integration is complete only for the specific capability that passes its adapter-level tests; documentation or source declarations do not promote it to runtime status.


## Application routing and ownership

The portfolio-level mapping of repository-owned systems into their primary product applications is maintained in [Portfolio Application Routing v1](PORTFOLIO_APPLICATION_ROUTING_V1.md), with the machine-readable registry at [portfolio-application-routing.v1.json](../federation/portfolio-application-routing.v1.json) and its [schema](../schemas/portfolio-application-routing.v1.schema.json). This map names application-level routes while preserving each repository's actual implementation and existing public symbols. A route is not evidence that an adapter or runtime call has already been implemented.


## Repository access observation — 2026-12-25

The registry retains ten portfolio relationships. During the 2026-12-25 GitHub API observation, eight repositories were resolvable by the connected integration: Reaper, Pytyliki, DAK, OPlague, VentuSample, Kaskad, SAM and Kungen. The API returned HTTP 404 for Ynifed and MEMENTO.

Those two entries remain in the portfolio because a 404 does not distinguish deletion from a private repository, rename, permission boundary or other unresolved access condition. Their access state is `unavailable`; do not treat them as verified active repositories or enable automated writes against them until a later observation succeeds. Their documented relationship maturity remains separate from repository accessibility.

The portfolio catalogue deliberately keeps the ten registered identities while the SAM automation allow-list controls which repositories are actively scanned. Access observations are timestamped and must be refreshed before restoring automation.
