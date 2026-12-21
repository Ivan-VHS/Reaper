# Ivan-VHS cross-repository coordination v1

## Purpose

The Reaper repository is the control-plane and manifest authority for the SaaS backend compatibility train. The manifest pins every participating repository to an immutable commit and declares the shared RForge contract, component version, conformance source, workflow, dependency edges and required pass marker.

This is a scoped SaaS-backend compatibility sub-train, not a replacement for Ivan-VHS's global release authority. DAK's existing `tools/ivhs_release_orchestrator.py`, `federation/ivhs-release-policy.v1.json` and migration-review gate remain authoritative for the full ecosystem catalog and stable release. Passing this Reaper matrix does not bypass those global release gates.

## Repositories in this train

- Reaper — tenant identity, capacity admission, job lifecycle, audit and the canonical contract.
- Pytyliki — tenant-scoped and bounded compute policy.
- DAK — tenant-bound OS service boundary.
- OPlague — tenant-scoped local evidence policy.
- VentuSample — deterministic offline audio workspace policy.
- Kaskad — deterministic research workspace policy.

Each repository carries `.ecosystem/component.json`. The central `ecosystem/manifest.v1.json` is authoritative for the release-train snapshot; child descriptors are checked against it. Child CI workflows pin the same Reaper runtime commit and include the descriptor in their path filters.

## CI and delivery flow

1. The manifest job validates the schema-level invariants, immutable refs, unique repository/component identities, dependency graph and Reaper self descriptor.
2. The component matrix checks out each exact commit from the manifest, verifies its descriptor and required files, then runs its RPR policy regression suite using the exact Reaper runtime SHA.
3. The readiness job runs only after every component job succeeds. It creates a deterministic JSON readiness record and SHA-256 digest and uploads them with the manifest as a GitHub Actions artifact.
4. Every repository retains its local conformance workflow. The central matrix is an additional integration gate, not a replacement for local checks.

## Versioning and promotion

- The current train is `saas-backend-v1`, compatibility profile `rforge.saas-control-plane.v1`, component version `1.0.0`.
- `ref: self` is reserved for the Reaper control-plane component. Every other component and the shared runtime must use a full 40-character commit SHA; mutable names such as `main`, tags or `latest` are rejected.
- The current manifest is a preview snapshot of the six open PR branches. After those PRs are reviewed and merged, refresh the manifest to the resulting canonical main-branch commit SHAs and rerun the entire matrix before creating a release tag.
- A passing readiness artifact proves only the declared source snapshot passed its manifest and policy gates. It does not deploy hosted infrastructure or claim production SaaS availability.
The generated record uses `status=ci-ready` and `promotion_status=not-promoted`; this workflow does not perform stable promotion. The listed promotion requirements must be satisfied by the global release process before a stable version is declared.

- Auto-publishing is disabled. Promotion requires all component gates and explicit human approval.

## Security boundaries

The coordinator uses read-only repository permissions and checks out public repositories at immutable SHAs. It does not need a cross-repository write token, does not dispatch privileged remote workflows, and does not open network listeners. Product-specific policies remain restrictive: offline audio rendering, local evidence inspection, bounded compute and research workspaces are not converted into remote execution services by this integration.
