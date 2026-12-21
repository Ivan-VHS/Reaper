# Reaper Ecosystem Application Adoption — Design v1

**Date:** 2026-12-13  
**Status:** approved direction; implementation evidence is tracked separately  
**Scope:** Reaper Core plus eight consuming repositories (nine repositories total)

## Intent

Make Reaper the canonical executable language for new application behavior, domain policy, workflow orchestration and canonical conformance tests in every repository in the Ivan-VHS application portfolio. Each repository receives a real, independently testable Reaper application entry point and retains ownership of its domain data, native mechanisms and release process.

This is an incremental migration, not a bulk rewrite. Existing implementations remain in place until a Reaper implementation demonstrates observable parity for the migrated contract.

## Goals

1. Complete the Reaper compiler/runtime foundations needed by real applications: typed front end, verified HIR/MIR/LIR, optimization invariants, execution and deterministic bootstrap.
2. Deliver a runnable Reaper application slice in each of the nine repositories.
3. Keep application policy in Reaper and bounded native mechanisms behind explicit, versioned host/ABI contracts.
4. Preserve product-specific boundaries, public APIs, serialized formats, ABI layouts, deterministic behavior and user-visible behavior.
5. Require current-commit test/build/security evidence before marking any application slice implemented or production-ready.
6. Retire legacy application behavior only after parity evidence and a reviewed migration.

## Non-goals

- Rewriting all native code, UI frameworks, DSP, operating-system kernel code or hardware-facing mechanisms in Reaper.
- Merging domain grammars or moving domain-owned data into the Reaper repository.
- Treating source files, manifests, parsers, scaffold output, mock adapters or design documents as proof of executable support.
- Claiming full self-hosting, backend parity or production readiness before their acceptance gates pass.
- Enabling ambient filesystem, network, process, device, driver, MMIO, DMA or firmware access from Reaper programs.

## Selected approach

**Option A — Reaper as the canonical application language, with narrow native adapters.** Reaper owns application behavior, contracts, orchestration and policy. Native C/C++ remains where it is required for execution, OS interfaces, hardware, ABI, DSP, UI integration or measured performance. Each adapter is versioned, bounded, capability-gated and independently tested.

Alternative B would rewrite all application and native surfaces in Reaper. It was rejected because it would discard working domain engines and widen compiler/runtime migration risk before the language has complete bootstrap and backend parity.

## Portfolio order

The sequence is binding:

1. **Reaper Core:** compiler, Typed IR, HIR/MIR/LIR, optimization passes, verifier, runtime and bootstrap.
2. **Pytyliki:** first full Reaper application client; actual use of its versioned native ABI.
3. **OPlague:** read-only device/driver diagnostics and evidence reports.
4. **Ynifed and SAM:** contract/federation decision workflows and safe GitHub merge policy.
5. **MEMENTO and Kaskad:** typed state/record workflows and deterministic mathematical/research computation.
6. **DAK:** Reaper application/system layer while retaining native kernel and privileged boundaries.
7. **VentuSample:** Reaper production orchestration over the existing specialized audio/DSP engine.
8. **Portfolio closure:** all nine repositories have a runnable Reaper app, repo-local tests, conformance evidence, documentation and release gates.

## Repository ownership and application intent

| Repository | Reaper application responsibility | Native/domain code that remains |
|---|---|---|
| Reaper | Compiler, package/tooling, Studio workflows, application orchestration and conformance | Target code generation, ABI, OS/editor host integration and measured native primitives |
| Pytyliki | Workbench workflows, processor profile/measurement policies and report orchestration | C11 CPU/memory/numeric mechanisms, target-specific execution and native ABI |
| OPlague | Inspection plans, evidence normalization, report assembly and review workflow | Device inventory and bounded package/signature parsing; all inspection remains read-only |
| Ynifed | Decision lifecycle, repository graph, contract evaluation and evidence orchestration | Existing C11 YNI parser/graph primitives and durable archive/storage adapter |
| SAM | Merge eligibility, policy explanation, queue planning and audit orchestration | Narrow GitHub API/CLI effect adapter; only adapter may request auto-merge |
| MEMENTO | Task/memo/alert lifecycle, deterministic projections, undo and workflow policy | Native RIFT/Capsule persistence and Qt/host integration as needed |
| Kaskad | Research workflow, typed claim/experiment records, deterministic report generation | Exact arithmetic/reference primitives and scientific source material; computation never substitutes for proof |
| DAK | Application lifecycle, service policy, capabilities and host orchestration | Kernel, boot, memory, drivers, compositor/OS APIs, ABI and privileged mechanisms |
| VentuSample | Generation sessions, style/seed orchestration, project workflow and export policy | C11/C++ DSP, audio buffers/devices and performance-critical rendering |

OPlague's existing OPL/OPLAG semantics, VentuSample's domain audio syntax, and Ynifed's YNI manifest language remain separately owned. Reaper becomes the cross-project application/policy language; it does not erase those languages or their contracts.

## Runtime and application contract

Every repository must define a repo-owned application package with:

- a stable application ID and versioned manifest;
- one explicit Reaper entry point (.rpr) and declared module imports;
- typed input/output records, validation rules and stable error codes;
- an explicit effect/capability declaration for every host interaction;
- resource limits, deterministic configuration and seed handling where relevant;
- a narrow versioned native adapter contract, when native work is needed;
- positive, negative, malformed-input, boundary and deterministic replay fixtures;
- a conformance command that can be run from a clean checkout;
- documentation of supported behavior, unsupported behavior and migration status.

Application code must not obtain authority merely by naming an adapter or declaring an effect. The host must enforce granted capabilities. Missing or unknown authority fails closed.

## Core compiler/runtime acceptance

The Reaper Core track must establish, in staged compatible revisions:

1. Normative grammar, semantics, source identity and span rules.
2. Typed AST with binding identity, complete supported type information, explicit effects and canonical source provenance.
3. HIR, MIR and LIR contracts with typed operands, explicit control-flow graph and SSA/use-def invariants.
4. Verifier execution before/after each pass and before VM/native consumption.
5. Optimization pass preconditions, postconditions, budgets and semantic-preservation fixtures.
6. A shared backend boundary; unsupported backend operations fail explicitly.
7. Runtime-owned error, memory/resource and host-effect contracts.
8. Reproducible bootstrap stages from clean sources; two consecutive rebuild stages must agree under pinned toolchain/target metadata and pass the same conformance corpus.

The current roadmap records Typed AST/IR and self-hosting as partial, a one-block lowering slice, and bootstrap as preflight only. These are the baseline limitations, not completed gates.

## Migration policy

For each vertical slice:

1. Record the legacy behavior and contract.
2. Add the Reaper-native conformance test first.
3. Implement the Reaper module and only the native adapter actually needed.
4. Run differential/parity tests against the legacy implementation.
5. Verify build, test, security and deterministic replay on the current commit.
6. Mark the slice candidate-for-review; require independent review.
7. Retire or reduce the legacy path only in a separate reviewed step after parity remains green.

Do not delete an implementation merely because a Reaper source file exists.

## Production-readiness gate

A release candidate must pass all applicable checks on a clean isolated runner:

- Reaper application manifest/schema validation;
- source parse, typecheck, effect/capability validation and IR verification;
- complete repo conformance and regression suite;
- differential parity suite for migrated behavior;
- clean release build and execution smoke test;
- deterministic replay/build evidence where applicable;
- static analysis, dependency and secret/security checks;
- resource and load tests appropriate to the domain;
- native ABI/host adapter tests where used;
- documentation/API/release metadata checks;
- independent review with no unresolved critical/high findings.

Production-ready is scoped to a named application version, commit, target and evidence set. A subsequent source or dependency change invalidates that attestation until the affected gates are rerun.

## Governance and delivery

- Work on focused feature branches; do not bypass repository rules or required reviews.
- Protect main with pull-request, CI and review rules before enabling automatic merge. Auto-merge must never bypass required checks.
- Pin action/dependency versions and build toolchains; avoid floating latest tags.
- Generate release notes/README version metadata from versioned release data and verify parity.
- Keep per-repository task plans and evidence local to the repository; Reaper stores the canonical cross-repository language/application policy.
- Report verified, partial, blocked and planned states distinctly.

## Open engineering decisions for the per-repository plans

The detailed project plans must resolve exact module paths, host adapter APIs, test commands, supported targets, manifest schemas and legacy parity fixtures after reading each repository's AGENTS.md, language profile, workstream map and existing implementation. These are implementation details, not permission to change the selected ownership boundaries.
