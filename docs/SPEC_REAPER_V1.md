# SPEC-REAPER-v1

**Contract:** `reaper.specification/v1`  
**Plan IR:** `reaper.plan-ir/v1`  
**Status:** normative v1 contract for deterministic policy plans and compatibility gates  
**Language authority:** [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md) and [implemented grammar v1](REAPER_LANGUAGE_GRAMMAR_V1.md)

## 1. Authority and scope

This specification freezes the Reaper-owned policy and planning boundary. Reaper owns:

- declarative policies, admission constraints and compatibility decisions;
- dependency graphs and deterministic ordering;
- state-transition intent, preconditions and postconditions;
- the canonical Plan IR and its validation rules;
- contract identity and version compatibility.

Pytyliki owns bounded native validation and hardware-facing primitives. A Reaper plan may request evidence from Pytyliki, but it cannot grant MMIO, DMA, interrupt, clock, power, firmware or driver authority. DAK and trusted platform adapters remain responsible for privileged execution.

This document does not redefine the existing `.rpr` grammar or replace `reaper.semantic-core/v1`. Its normative sources are this document, [the JSON Schema](../schemas/reaper.plan_ir.v1.schema.json), [the Plan IR corpus manifest](../conformance/plan-ir/manifest.v1.json), and the executable validator. A parser, optimizer or backend must not silently widen the profile.

## 2. Version 1 profile

The v1 profile is intentionally small and deterministic.

| Area | v1 rule |
|---|---|
| Plan identity | Stable ASCII identifier, case-sensitive |
| Graph | Directed acyclic dependency graph, at most 256 nodes |
| Ordering | Topological order; lexical node ID tie-break for canonical traversal |
| Effects | Explicit declaration and explicit caller grant; fail closed |
| Determinism | Required; clock, network, process and randomness effects are rejected |
| Budgets | Explicit maximum steps and memory bytes; overflow is an error |
| State changes | Explicit from-state, to-state and guard contract |
| Compatibility | Exact contract identity and version; no implicit major-version fallback |
| Serialization | UTF-8 JSON, canonical object-key ordering, compact separators |
| Mutation | Validation is read-only; it never executes a plan |

The v1 model does not claim distributed scheduling, rollback execution, concurrency, dynamic graph mutation, policy learning or automatic privilege acquisition. Those are future versioned extensions.

## 3. Plan document

A Plan IR document has the following top-level fields:

- `schema`: exactly `reaper.plan-ir/v1`;
- `plan_id`: stable plan identifier;
- `version`: integer `1`;
- `deterministic`: exactly `true` in this profile;
- `budgets`: positive `max_steps` and non-negative `max_memory_bytes`;
- `declared_effects` and `granted_effects`: arrays from the v1 effect catalogue;
- `compatibility.requires`: exact contract identifiers and SemVer versions;
- `nodes`: ordered policy operations.

A node contains an `id`, `kind`, `depends_on`, `effects` and a `cost` object. Optional `contract_ref` and `accepted_versions` are used by a compatibility-check node. A state-transition node must also contain `transition.from`, `transition.to` and `transition.guard`.

### Node kinds

| Kind | Meaning |
|---|---|
| `source` | Introduces an already-authorized input or evidence record |
| `policy_check` | Evaluates a named, deterministic policy |
| `compatibility_check` | Checks a required contract against an explicit accepted-version set |
| `transform` | Produces a derived, bounded value |
| `state_transition` | Describes an allowed lifecycle transition guarded by a named contract |
| `sink` | Produces a report or an admission decision; does not perform privileged work |

A graph is valid only when every dependency names an existing node, no node depends on itself, no dependency cycle exists, and every node is reachable from at least one root. The canonical validator returns a deterministic topological order; it does not reorder the source document in place.

## 4. Effects and capability policy

The closed v1 effect catalogue is:

`file.read`, `file.write`, `process`, `clock`, `network`, `device.read`, `device.write`, and `randomness`.

Every node effect must be present in `declared_effects`; every declared effect must be present in `granted_effects`. Unknown effects and duplicate entries are errors. A deterministic plan additionally rejects `process`, `clock`, `network` and `randomness`. Device effects are metadata for a trusted adapter only: passing validation is not permission to touch a device.

## 5. Budgets

The validator sums node step and memory costs using checked unsigned arithmetic. The sum must not exceed the top-level budgets. A zero memory budget is valid and means that the declared plan itself reserves no memory; it is not a proof that an arbitrary implementation has no hidden allocation. A runtime claiming a no-allocation guarantee must separately prove and test its implementation path.

No budget is inferred from source length, host capacity or ambient machine state. Missing, negative, non-integer, boolean-as-integer or overflowing values are rejected.

## 6. State transitions

A `state_transition` node must name distinct non-empty `from` and `to` states plus a non-empty `guard` contract identifier. The guard is a reference to a policy contract; the Plan IR validator checks its presence and shape, not the truth of the policy itself.

A transition record is declarative. It does not mutate Repository OS, DAK, a package repository, a driver or a running process. The owning lifecycle service must independently revalidate the guard at the point of action and record evidence/provenance.

## 7. Compatibility

Compatibility requirements use exact identifiers and SemVer triples. A compatibility-check node must reference one declared requirement and list one or more accepted versions. Version comparison in v1 is exact; ranges, prerelease negotiation and compatibility inference are outside this profile. Unknown contracts and empty version sets are rejected.

A successful compatibility check means that the plan's declared version set admits the required version. It does not prove ABI layout, binary safety or runtime behavior; those require the owning conformance suite.

## 8. Diagnostics

The bootstrap validator exposes stable codes:

| Code | Meaning |
|---|---|
| `RPR-PLAN-0001` | Invalid document or schema identity |
| `RPR-PLAN-0002` | Invalid node, identifier or node kind |
| `RPR-PLAN-0003` | Unknown dependency or graph cycle |
| `RPR-PLAN-0004` | Unknown, undeclared or ungranted effect |
| `RPR-PLAN-0005` | Invalid or exceeded resource budget |
| `RPR-PLAN-0006` | Invalid or incomplete state transition |
| `RPR-PLAN-0007` | Invalid contract compatibility declaration |
| `RPR-PLAN-0008` | Effect violates deterministic profile |

The machine-readable code and path are stable. Human-readable message text is explanatory and is not a machine interface.

## 9. Implementation maturity

The Plan IR schema, standard-library validator, valid/invalid JSON corpus and CI test entry point are part of this change. They are a bootstrap contract implementation, not a claim that the current `.rpr` parser emits Plan IR or that every Reaper backend consumes it.

The following remain explicit compiler integration gates:

1. a Reaper-authored source producer from typed AST/IR to `reaper.plan-ir/v1`;
2. a Reaper-native validator with parity against this corpus;
3. SourceMap/Span propagation from `.rpr` source to Plan IR nodes;
4. optimizer and backend precondition/postcondition verification;
5. differential tests across tree-walk, VM and native compiler paths.

Until those gates pass, this contract must be labeled `contract-and-bootstrap-validator`, not `compiler-complete` or `Spec-Compliant v1.0`.

## 10. Versioning and RFC governance

The language/toolchain, Plan IR schema, native ABI and serialized artifact are independent compatibility surfaces.

| Surface | Version identity | Change policy |
|---|---|---|
| Reaper toolchain | SemVer | Patch fixes implementation defects without changing accepted semantics; minor adds opt-in capabilities; major may change source or semantic behavior |
| Plan IR contract | `reaper.plan-ir/v1` | This v1 shape and its diagnostic meanings are frozen; incompatible changes require a new schema major identity |
| Reaper Semantic Core | `reaper.semantic-core/v1` | Versioned independently from Plan IR and toolchain releases |
| Native ABI / DABI64 | ABI-specific version | Layout or calling-convention changes require a new ABI major version |

The normative v1.0 Plan IR corpus is immutable after acceptance. A correction to an implementation must add regression evidence without silently changing the expected meaning of an existing fixture. A semantic correction requires a reviewed RFC, a new schema/contract version where compatibility is affected, and positive plus negative fixtures in the same change.

Every RFC must use [RFC_TEMPLATE.md](RFC_TEMPLATE.md), name affected repositories, explain compatibility and privilege boundaries, and include executable acceptance evidence. A cross-repository change is not complete until Reaper, Pytyliki, DAK and Repository OS contract impacts have been reviewed.

## 11. Golden path

The golden fixture `conformance/plan-ir/valid-release-plan.json` demonstrates the intended boundary:

1. inspect source and evidence;
2. verify the Pytyliki C ABI contract version;
3. evaluate the named release policy;
4. describe `planned -> admitted` with an explicit guard;
5. emit an admission report.

No package is published and no device or process is touched by validation.
