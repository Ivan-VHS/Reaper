# Repository OS semantics v1 — Package Knowledge IR and policy plans

**Semantic owner:** Reaper Semantic Core.  
**Contract family:** ivan-vhs.repository-os.v1.  
**Plan exchange:** reaper.repository-plan.v1.  
**Status:** specified policy layer; source grammar, runtime bindings and execution are not claimed.

Reaper owns the meaning of repository relationships and the decision whether a proposed lifecycle transition is admissible. It does not become the scanner, package downloader, signature engine, repository publisher or privileged executor.

## 1. Package Knowledge IR

The IR represents versioned repository facts and typed relations:

- Package and PackageVersion are different identities.
- Artifact identifies exact bytes and a digest; it is not a package identity.
- RepositoryIndex maps package versions to exact artifact records.
- depends_on and pre_depends_on retain version constraints and target architecture.
- conflicts_with and breaks are explicit incompatibility edges.
- provides and replaces are separate relations and must not be collapsed.
- built_from and derived_from preserve source/build lineage.
- signed_by points to signature/key evidence; it does not itself mean trusted.
- parent_snapshot records lineage, not inherited validity.

The IR is an analysis view over validated records. It is not a second package database and must preserve the original producer's identifiers, source spans and evidence references.

## 2. Verification profiles

### Engineering Profile

Checks source revision identity, project-contract versions, build provenance, declared dependency closure, API/ABI compatibility, schema compatibility, license metadata presence and cross-repository drift. A project status label is not proof: each claim must link to source, test, build or review evidence.

### Package Profile

Checks package/version identity, architecture and ABI constraints, dependency closure, conflicts/breaks/provides, artifact digests and sizes, signature validity against an explicit trust policy, repository freshness, channel admission and rollback safety.

The profile must distinguish integrity from authenticity, authenticity from safety, and candidate compatibility from verified compatibility. Unknown or unavailable evidence cannot be promoted to pass.

## 3. Plan IR and verifier

A repository plan is a typed, versioned, declarative proposal. It declares:
- the target repository and snapshot;
- the source and evidence records it relies on;
- ordered verification or transformation descriptions;
- preconditions and expected postconditions;
- required effects/capabilities and resource limits;
- failure behavior and a rollback/compensation proposal.

The verifier is pure with respect to the host: it validates structure, types, graph constraints, trust policy, dependency closure, resource bounds and state-transition rules. Its result is an admission decision with reason codes and evidence references. A valid plan is not executed, published, installed or activated by Reaper.

The current Schema Core, parser and Semantic Core remain normative. This contract does not add new executable syntax or imply that every runtime/backend implements the plan. A future source-level facade must pass Semantic Core conformance and typed IR differential fixtures before it can be described as implemented.

## 4. Graph and dependency rules

- Resolve dependency constraints against a fixed repository snapshot, never a moving index.
- Build deterministic dependency closure in dependency-first order.
- Detect strongly connected components, self-dependencies and missing providers.
- Preserve cycle groups in diagnostics. A target package format/profile decides whether a cycle is permitted; the graph layer must not silently break it.
- Check architecture, ABI and declared runtime constraints separately.
- Do not infer a provider from package names or fuzzy matches.
- Treat recommends/suggests as policy-specific optional relations, not hard dependencies unless the selected profile says so.

## 5. Trust and rollback policy

A package is admissible only if the selected trust profile is satisfied. Hashes establish byte identity; a valid signature establishes authenticity only against a selected trusted key and applicable validity/revocation policy. Freshness checks include Date/Valid-Until or an equivalent repository policy. Acquire-By-Hash is a retrieval consistency mechanism, not anti-downgrade protection.

Rollback verification is a new proposed transition. It checks target snapshot identity, previously verified state, dependency and ABI compatibility, data migration reversibility, bootability/health requirements and explicit anti-downgrade authorization. Reaper emits a decision; Duck owns activation and recovery.

## 6. Effects and capability boundary

Plans name effects explicitly. Repository reads, local report writes, artifact publication, key administration, package installation, driver operations and system activation are different capabilities. The default verification profile grants no mutation or privileged execution. A plan cannot gain authority simply by containing a step that requests it.

## 7. Conformance gates

- Golden Package Knowledge IR fixtures with stable identity and source/evidence references.
- Positive and negative tests for version constraints, conflict edges, provides/replaces, missing dependencies and cycles.
- Signature and freshness decision fixtures (valid, invalid, unknown, expired, revoked, stale and not checked).
- ABI/architecture compatibility fixtures and channel-transition rules.
- Rollback fixtures covering data migration, known-good target, anti-downgrade exception and failed health gate.
- Semantic Core conformance for every supported source facade and backend.
- Differential results for deterministic ordering, diagnostics and failure codes.

**Maturity:** this document and schema specify the policy interface. They do not implement a repository client, package manager, source DSL, plan executor or Duck system service.
