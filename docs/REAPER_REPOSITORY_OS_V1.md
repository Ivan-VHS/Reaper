# Reaper Repository OS Integration v1

**Contract:** `reaper.repository-os/v1`  
**Status:** specified with a Reaper-native structural and policy validator  
**Normative inputs:** [machine contract](../language/repository_os.v1.json), [Semantic Core v1](REAPER_SEMANTIC_CORE_V1.md), [Typed AST v1](../language/typed_ast.v1.schema.json), [Reaper IR v1](REAPER_IR_V1.md)

## 1. Purpose and ownership

Repository OS is a versioned ontology and evidence model for the full engineering and package lifecycle. Reaper owns the formal meaning of entities, relationships, contracts, constraints, deterministic knowledge projections and declarative plans. It does not become a second package server, source-code scanner, Git host, signer, updater or operating system.

The responsibilities remain separated:

| System | Owns | Must not absorb |
|---|---|---|
| **Reaper** | Canonical ontology, stable identity, contract semantics, KnowledgeIR, PlanIR, dependency/policy verification, lifecycle rules | Repository crawling, privileged Git writes, package hosting, signature key custody, installation |
| **Pytyliki** | Bounded local repository inventory, source/schema/test/package inspection, diagnostics, evidence collection and snapshot integrity checks | Language semantics, global ontology authority, package distribution |
| **Duck OS (DAK repository)** | Package repositories, indexes, channels, signed distribution, installation/update transactions, snapshot storage and recovery execution | Reaper language semantics or Pytyliki's engineering scanner |

A cross-repository edge is a contract, not a hidden runtime dependency. Adapters exchange versioned records and evidence; reciprocal conformance is required before an integration is called complete.

## 2. Two repository classes

**Engineering repositories** contain source, documentation, tests, schemas, contracts, architecture decisions, roadmaps and evidence. Their identity/history is append-only and their dependency graph is checked before a plan is accepted.

**Package repositories** contain immutable package versions, indexes, channels, dependency metadata, signatures and snapshots. They have a separate entity and storage lifecycle. A package repository is not modeled as a source repository with a different label.

This prevents source history, build provenance, package publication and deployment state from being collapsed into one ambiguous "repository" object.

## 3. Canonical record layouts

The Reaper-native validator uses bounded positional records for the v1 bootstrap. Their field order is part of the contract; a future named-field representation must be a versioned schema successor, not an in-place reinterpretation.

| Record | Fields |
|---|---|
| Evidence | `[id, claim_id, subject_sha256, source_id, kind, status]` |
| Contract | `[id, owner_id, semver, requirements, guarantees, verified_evidence_ids]` |
| Engineering Repository | `[schema, id, semver, owner_id, ontology_semver, module_graph, contracts, history]` |
| Architecture Module | `[module_id, dependency_module_ids]` |
| History Event | `[event_id, lifecycle_state, subject_sha256, verified_evidence_id]` |
| Artifact | `[schema, id, source_repository_id, source_revision, recipe_sha256, toolchain_sha256, content_sha256, signature_id, verified_evidence_id]` |
| Package Repository | `[schema, id, packages, channels, snapshot_ids, signature_ids, index_ids, dependencies]` |
| Package | `[package_id, semver, artifact_id, content_sha256, signature_id, verified_evidence_id]` |
| Snapshot | `[schema, id, generation, content_sha256, parent_snapshot_id, publication_state, signature_id, verified_evidence_id]` |
| KnowledgeIR | `[schema, nodes, edges, constraints]` |
| Knowledge Node / Edge / Constraint | `[id, kind, semver, content_sha256, evidence_id]` / `[id, source_id, target_id, relation, evidence_id]` / `[id, target_id, expression, evidence_id]` |
| PlanIR | `[schema, id, target_ids, ordered_operations, preconditions, postconditions, evidence_ids, effects]` |
| Plan Operation | `[id, action, target_id, earlier_operation_dependencies, input_sha256]` |
| Approval Policy | `[schema, auto_approve, auto_merge, merge_method, require_branch_protection, allow_bypass]` |

Evidence kinds are `source`, `build`, `test`, `review` and `attestation`. Evidence status is `verified`, `pending` or `rejected`. A contract can reference only evidence marked `verified`. Digest-bearing artifacts, snapshots, KnowledgeIR nodes and lifecycle events additionally require the evidence subject digest to equal the entity's exact SHA-256 digest.

Git commit revisions accept 40- or 64-character hexadecimal identifiers. Content, recipe, toolchain and subject digests use 64-character SHA-256 hex. A digest is not a signature and is not an authenticity claim.

## 4. KnowledgeIR and PlanIR

**KnowledgeIR** is the deterministic, versioned graph projection of repositories, concepts, contracts, architecture modules, dependencies, artifacts and evidence. Nodes have stable entity IDs and schema versions. Edges are typed and retain the contract or evidence that justifies the relation. Conflicting ownership or incompatible versions are surfaced as conflicts; the system never silently resolves them with last-writer-wins.

**PlanIR** is a declarative sequence of operations with target IDs, preconditions, postconditions, required evidence and declared effects. Each operation has a stable ID, one of the bounded action names, a declared target, an input digest and dependencies that must point only to earlier operations. A plan can request inventory, validation, build, snapshot, publish, promote, install, update or recovery work. The responsible peer executes the operation under its own authorization and transaction model. Reaper validates and explains the plan; it does not execute privileged operations.

**PackageRepository** is a separate package-domain record. Reaper validates package metadata, signature IDs, artifact/snapshot references, channels, indexes and an acyclic dependency graph. It does not store packages, own signing keys, verify cryptographic signatures or promote channels.

The dependency planner uses a deterministic dependency-first order. If multiple modules are ready, their original stable registry order is the tie-break. Cycles, missing modules, duplicate IDs and undocumented dependencies are rejected before a plan is produced.

## 5. Invariants and lifecycle

The lifecycle is:

`IDEA → SPECIFICATION → CONTRACT → ARCHITECTURE → IMPLEMENTATION → BUILD → ARTIFACT → PACKAGE → SIGNATURE → REPOSITORY → SNAPSHOT → DISTRIBUTION → INSTALLATION → VALIDATION → OPERATION → UPDATE → RECOVERY`

Only explicit transitions are accepted. `OPERATION → UPDATE`, `OPERATION → RECOVERY`, `UPDATE → OPERATION`, `UPDATE → RECOVERY` and `RECOVERY → OPERATION` are the controlled return paths. Skipping a stage is not a valid lifecycle transition.

Core invariants:

1. Every engineering repository has a stable identity, owner, SemVer, ontology version, architecture, contracts and append-only history.
2. Every module dependency resolves to a declared module; dependency cycles are rejected.
3. Every contract has requirements, guarantees, an owner, a version and verified evidence.
4. Every artifact records source, build recipe, toolchain, content digest, signature identity and provenance evidence.
5. Every snapshot is sealed and evidence-backed, has a content digest and signature identity, and names the exact preceding generation.
6. Sealed/published snapshots are immutable. A change creates a new generation.
7. Knowledge synchronization is versioned and conflict-aware. No destructive implicit merge is allowed.
8. Every plan exposes preconditions, postconditions, evidence and effects before execution.

The first validator implements these structural gates in [`selfhost/repository_os.rpr`](../selfhost/repository_os.rpr). It is not a persistent database, a cryptographic signature verifier or a complete graph database.

## 6. Automatic approval and promotion

The v1 policy enables automatic **policy approval** and squash auto-merge eligibility. Approval is a deterministic decision over the exact current head and all required gates:

- repository/PR identity and head revision are current;
- required workflows, all check-runs and commit statuses succeed;
- repository contracts and quality policies pass;
- provenance and signature verification succeed;
- review threads are resolved and no change-requested review is outstanding;
- GitHub confirms the PR is clean and mergeable;
- branch protection is active.

The policy requires squash merge and forbids branch-protection bypass. A policy approval is not a fabricated GitHub reviewer identity. GitHub's own branch/ruleset requirements remain authoritative: where the provider requires a human approving review, the merge remains queued until that native requirement is satisfied. Fork-origin PRs are excluded from privileged automation. Any failed or unreadable gate blocks promotion and is reported.

This document specifies the desired policy. It does not claim that GitHub branch protection is active in the current repository configuration; verify provider settings separately before relying on automatic merge.

## 7. Reaper-native validator maturity

Implemented in this increment:

- record-shape, identifier, SemVer, revision and SHA-256 checks;
- evidence registry uniqueness, verified-reference checks and exact subject-digest binding;
- contract ownership/requirement/guarantee/evidence checks;
- architecture and package dependency validation with deterministic topological order;
- KnowledgeIR node/edge/constraint validation and PlanIR target/order/effect validation;
- PackageRepository metadata validation without package storage or signature cryptography;
- repository history checks against lifecycle states and evidence;
- artifact provenance record checks;
- snapshot parent/generation/integrity checks;
- explicit lifecycle transition validation;
- auto-approval policy decision with all gates and branch-protection enforcement;
- positive and negative executable fixtures in the Reaper source module.

Not implemented by this increment:

- filesystem/Git inventory collection;
- package storage, indexes, signing key management or signature cryptography;
- persistent immutable snapshot storage and atomic channel promotion;
- cross-repository network synchronization;
- automatic recovery execution;
- KnowledgeIR/PlanIR serialization and long-lived database storage;
- a GitHub automation adapter that produces provider-side review approvals.

Those operations remain with Pytyliki, Duck OS (DAK repository) or a separately authorized provider adapter. The validator is local, deterministic and side-effect free.

## 8. Integration sequence

1. Pytyliki publishes a bounded inventory/evidence snapshot with source identity and content digests.
2. Reaper validates schemas, canonical IDs, ownership, contracts, dependency graphs and evidence links; it emits KnowledgeIR and a deterministic PlanIR.
3. Duck OS (DAK repository)'s package layer validates package metadata, dependency closure, signatures and snapshot ancestry.
4. The distribution adapter promotes a sealed snapshot only when its own transaction and policy gates pass.
5. Recovery selects a previously verified snapshot and produces an explicit restore plan; Duck OS executes it under platform policy.
6. Every stage appends evidence and a new version. No prior evidence or published snapshot is edited in place.

## 9. Conformance and exit gates

The Reaper-native source module contains positive and negative checks for malformed versions/digests, missing evidence, duplicate/missing/cyclic dependencies, unverified contract evidence, invalid artifact revisions, broken snapshot ancestry, illegal lifecycle skips, failed quality gates and inactive branch protection.

A capability is not marked complete until:
- the .rpr validator runs in the supported conformance harness;
- JSON Schema and machine-contract validation are wired into CI;
- a Pytyliki-produced inventory fixture passes both positive and negative validation;
- Duck OS validates the same package/snapshot fixtures;
- the KnowledgeIR and PlanIR wire formats have deterministic golden vectors;
- repository protection/rulesets and auto-merge policy are verified at the provider level.

