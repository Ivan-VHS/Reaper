# Ecosystem topology and cross-repository integration audit

**Audit date:** 2026-12-25  
**Coordinator:** Reaper  
**Scope:** nine repositories visible through the connected GitHub account; current `main` trees and selected manifests, architecture contracts, federation descriptors, README navigation, tests and CI definitions.  
**Status:** topology audit completed; corrective work is classified below. This report is not a claim that every source file was line-by-line reviewed or that every declared adapter is operational.

## 1. Executive result

The nine visible repositories contain **17,385 tracked files**. All nine recursive Git trees were returned without truncation. The root README files expose **528 internal relative links; all 528 resolve** against the corresponding repository tree.

The main problem is therefore not broken root navigation. It is inconsistent cross-repository topology: the same upstream projects appear in more than one checkout location, manifests disagree on where those checkouts live, integration maturity is described at different layers, and product/version data is not always reconciled between an upstream repository and its Duck integration copy.

| Repository | Tracked files | GitHub Actions workflow files |
|---|---:|---:|
| [Duck OS repository (DAK)](https://github.com/Ivan-VHS/DAK) | 5,371 | 176 |
| [Reaper](https://github.com/Ivan-VHS/Reaper) | 5,099 | 155 |
| [Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | 1,770 | 116 |
| [VentuSample](https://github.com/Ivan-VHS/VentuSample) | 1,398 | 101 |
| [OPlague](https://github.com/Ivan-VHS/OPlague) | 1,259 | 110 |
| [Kaskad](https://github.com/Ivan-VHS/Kaskad) | 1,018 | 86 |
| [Kungen](https://github.com/Ivan-VHS/Kungen) | 597 | 38 |
| [SAM](https://github.com/Ivan-VHS/SAM) | 592 | 46 |
| [Potreby](https://github.com/Ivan-VHS/Potreby) | 281 | 4 |
| **Total** | **17,385** | **832** |

The 832 workflow count is a file count, not a claim that all workflows are redundant or are currently passing.

## 2. Audit method and limits

1. Enumerated each repository's recursive `main` tree through the GitHub tree API; none of the nine responses was truncated.
2. Resolved every internal relative Markdown link in the nine root README files against the corresponding tree.
3. Compared Git blob IDs across the nine trees to identify exact byte-identical copies.
4. Inspected the portfolio registry, backend federation registry, component and adapter manifests, project contracts, hierarchy contracts, DAK federation records, submodule declarations, integration graph, representative validators, tests and workflow definitions.
5. Compared the DAK federation's four declared upstream pins with the current upstream `main` histories.

This is a repository-topology and contract audit, not a line-by-line review of all 17,385 files, a full static analysis of every source language, or a successful build of every project. Runtime claims below are limited to evidence explicitly present in the inspected manifests and integration graph.

## 3. Navigation and duplicate-source findings

### Root navigation

| Repository | Internal README links | Unresolved |
|---|---:|---:|
| DAK | 71 | 0 |
| Reaper | 76 | 0 |
| Pytyliki | 60 | 0 |
| OPlague | 51 | 0 |
| VentuSample | 56 | 0 |
| Kaskad | 51 | 0 |
| Kungen | 104 | 0 |
| SAM | 55 | 0 |
| Potreby | 4 | 0 |
| **Total** | **528** | **0** |

This verifies the root README links only. It does not certify every Markdown link in every nested document.

### Exact duplicate content

The blob comparison found **1,214 groups of identical content**, covering **3,301 file instances**. In **370 groups**, the same relative path and content occur in more than one repository.

Some copies are legitimate: licences, schema snapshots, pinned compatibility fixtures and shared policy baselines. Others may be independently maintained copies of tools, workflow files or design assets. The count is a review index, not a deletion list.

The same `.github/workflows/repository-completeness.yml` blob appears in six repositories. The portfolio also contains 832 workflow files overall. Shared workflows should be extracted only when their inputs, permissions, triggers, outputs and required check names are compatible. Domain-specific gates must remain local.

## 4. Critical finding: DAK federation topology is internally inconsistent

The current DAK `.gitmodules` declares eight submodule paths: two separate locations for each of four upstream repositories:

- `ecosystem/OPlague` and `federation/OPlague`
- `ecosystem/Pytyliki` and `federation/Pytyliki`
- `ecosystem/Reaper` and `federation/Reaper`
- `ecosystem/VentuSample` and `federation/VentuSample`

Each pair points to the same upstream URL but has a different gitlink commit SHA.

That conflicts with the current [DAK federation manifest](https://github.com/Ivan-VHS/DAK/blob/main/federation/repositories.v1.json), which declares one checkout path per project under `projects/<id>`. It also conflicts with the current [federation validator](https://github.com/Ivan-VHS/DAK/blob/main/tools/federate_repositories.py) and [federation tests](https://github.com/Ivan-VHS/DAK/blob/main/tests/test_repository_federation.py): they require the `.gitmodules` set to match the manifest exactly and require a Git submodule gitlink at every declared `projects/<id>` path. The current recursive tree instead shows regular tracked files below those `projects/*` paths, while the Gitlink entries are under `ecosystem/*` and `federation/*`.

**Conclusion:** the checked-in topology does not satisfy the repository's own federation contract and tests. If the current validation workflow executes these checks against this tree, the path-set and gitlink assertions should fail. This is a static conclusion from the current declarations and validator logic; no failed workflow run is claimed here.

The four commits in `federation/repositories.v1.json` are also different from the eight SHAs recorded by the current `.gitmodules` gitlinks. The manifest pins are historical snapshots relative to upstream `main`: Pytyliki is 4,241 commits ahead of its pin, Reaper 8,268, OPlague 2,568 and VentuSample 2,704. A frozen pin is valid when it is intentional and tested; it must not be silently advanced. The defect is that the manifest, checkout paths and actual gitlinks do not describe one unambiguous source set.

### DAK-owned source snapshots are not exact upstream copies

A second comparison mapped every regular tracked file below each DAK `projects/<id>/` directory to the corresponding relative path in the exact upstream commit declared by `federation/repositories.v1.json`. The comparison confirms that these directories are integration snapshots with local deltas, not drop-in Git submodules:

| Project | Upstream blobs at declared pin | DAK snapshot files | Exact same-path blobs | Different blobs | DAK-only paths | Upstream-only paths |
|---|---:|---:|---:|---:|---:|---:|
| Pytyliki | 347 | 332 | 318 | 9 | 5 | 20 |
| Reaper | 429 | 431 | 410 | 16 | 5 | 3 |
| OPlague | 288 | 293 | 255 | 31 | 7 | 2 |
| VentuSample | 283 | 288 | 257 | 25 | 6 | 1 |
| **Total** | **1,347** | **1,344** | **1,240** | **81** | **23** | **26** |

The DAK-only paths include explicit integration material such as `.dakstory/`, `docs/DAKSTORY.md`, and `scripts/dakstory.py`; Reaper's snapshot also contains DAK hardware-bridge code and tests. Some files shared with upstream have intentional content changes, including host integration docs, workflow files and bridge tests.

This rules out replacing `projects/*` with upstream gitlinks as a safe one-step cleanup. Treat each DAK-owned snapshot as a patch/overlay set until its provenance and patch series are extracted and reviewed. The future federation model must record separately: (1) upstream source repository and immutable commit, (2) local patch/overlay identity and digest, and (3) the exact assembled tree used by DAK builds.

### The three DAK source layers have different contents

The two actual submodule sets are not interchangeable with the DAK-owned `projects/*` snapshots:

- The four `federation/<Project>` gitlinks are smaller historical trees (200–339 tracked blobs each). Every path in those four trees is present in the corresponding `projects/<id>` snapshot, with many files changed and additional DAK-owned files added.
- The four `ecosystem/<Project>` gitlinks are much larger, near-complete upstream trees (1,209–4,894 blobs each). They contain hundreds or thousands of paths that are not part of the smaller DAK `projects/*` integration snapshots.
- The declared pins in `federation/repositories.v1.json` are a third set of commits. They are the closest content base for the DAK-owned project trees, but they are not the SHA values currently mounted at either submodule path set.

For the `federation/<Project>` submodules, the file comparison is:

| Project | Federation submodule blobs | DAK snapshot files | Exact blobs | Modified same-path files | DAK-only paths |
|---|---:|---:|---:|---:|---:|
| Pytyliki | 259 | 332 | 210 | 49 | 73 |
| Reaper | 339 | 431 | 282 | 57 | 92 |
| OPlague | 205 | 293 | 158 | 46 | 89 |
| VentuSample | 200 | 288 | 152 | 48 | 88 |

This supports a layered model rather than a direct folder rename: full upstream reference, selected historical federation reference, DAK-owned integration snapshot/patches, and the resulting build. The repository currently does not encode those relationships as separate fields or validate their provenance. The `ecosystem/*` and `federation/*` submodule roles also need to be documented or one set retired after its consumers are checked.

### Safe resolution decision required

Do not delete either set of submodules or replace the `projects/*` source trees until the build and adapter consumers are mapped. Choose and document one of these models:

- **Model A — submodules are the canonical source:** make one checkout path per upstream project canonical, preserve DAK-owned overlays outside the submodule, then update the manifest, tests and CMake/CI consumers together.
- **Model B — DAK keeps an owned integration snapshot:** keep the DAK-owned `projects/*` tree as the build input and make only one external reference set canonical. Extend the manifest so it explicitly distinguishes an owned integration snapshot from an external pinned source reference. Remove redundant checkout paths only after verifying that no workflow, script or release process consumes them.

Whichever model is selected, require one source identity per project, one authoritative commit pin per integration edge, a machine-checked path map and a clean recursive checkout test.

## 5. Cross-repository graph and current maturity

The current DAK [integration graph](https://github.com/Ivan-VHS/DAK/blob/main/federation/integration-graph.v1.json) declares five directed interfaces:

| Producer → consumer | Contract | Declared status | Meaning |
|---|---|---|---|
| Pytyliki → Reaper | `pytyliki.c-abi.v1` | `implemented_interop` | Explicit trusted-library path and ABI-version check |
| OPlague → Reaper | `oplage.device-snapshot.v1` | `implemented_interop` | Bounded, read-only JSON validation |
| DAK → Reaper | `DAK.hardware-inventory.v1` | `implemented_interop` | Redacted host inventory and read-only audit |
| OPlague → DAK | `oplage.gpu-telemetry.v1` | `policy_adapter_only` | Trusted normalized ingest is still required |
| VentuSample → Reaper | `ventusample.pack.v1` | `specified_only` | Metadata contract exists; consumer implementation is absent in the pinned Reaper checkout |

This is a useful starting graph, but it is not a complete graph of all nine repositories. It describes the four-peer DAK source federation and the interfaces explicitly recorded there.

### Ownership boundaries to preserve

- **Reaper:** canonical language semantics, compiler policy, shared typed contracts, effect/capability admission and cross-domain orchestration.
- **Pytyliki:** bounded native mechanisms and processor/host measurements; hardware inspection remains read-only by default.
- **Duck OS (DAK):** boot, kernel, DABI64, IPC, VFS, user-space services, Mora and application admission. A host workbench is not proof of a process running inside the kernel session.
- **OPlague:** device and driver-package evidence, compatibility candidates and explicitly authorized lifecycle transactions. Inventory is not authorization to mutate hardware.
- **VentuSample:** sole owner of audio production, sample generation, DSP, routing and rendering. Its real-time path must remain isolated from blocking control-plane work.
- **Kaskad:** mathematics, definitions, claims, proofs and reproducible research evidence. Computational output must not change proof status.
- **SAM:** merge eligibility, dependency-aware queue policy and decision receipts. GitHub remains the merge authority.
- **Kungen:** authored curriculum and handbook, with editorial provenance and practice-safety boundaries. No artificial Reaper runtime dependency.
- **Potreby:** separately versioned game source and a Duck/Mora/Illidia application integration. The Duck-owned port and upstream game source need explicit version/provenance linkage.

## 6. Registry and manifest drift

### Portfolio registry coverage

The Reaper portfolio registry currently has ten records: Reaper, Pytyliki, DAK, OPlague, VentuSample, Kaskad, Ynifed, MEMENTO, SAM and Kungen. The connected account exposed nine repositories in this audit: those eight overlapping records plus Potreby. Ynifed and MEMENTO were not present in the current connector-visible repository list; this does not establish that the upstream repositories were deleted. Potreby is not currently represented in the Reaper portfolio registry.

The older [alignment audit](ECOSYSTEM_ALIGNMENT_AUDIT_V1.md) describes a ten-repository snapshot from 2026-12-18. The present nine-repository inventory should supersede that snapshot for current connector-visible coverage.

### SAM matrix scope

[SAM's ecosystem matrix](https://github.com/Ivan-VHS/SAM/blob/main/ecosystem-repository-matrix.v1.json) lists DAK, OPlague, Pytyliki, Reaper, Kaskad, Ynifed and Kungen. It does not list VentuSample or Potreby. This may be an intentional list of SAM adapters rather than a complete portfolio inventory, but the file name does not make that scope clear. The matrix should distinguish `onboarded`, `not_onboarded`, `external_unavailable` and `not_applicable` rather than silently omitting projects or implying that every repository participates in SAM's actuator.

### Integration maturity is not one flat status

The reviewed manifests use different scopes:

- `project-contract.json` describes project capabilities and domain-to-domain contracts.
- `.ecosystem/adapter.json` describes an adapter to SAM's control plane.
- `.ecosystem/component.json` describes a component that consumes Reaper's RForge control-plane contract.
- Reaper's portfolio registry describes the portfolio-level relationship.
- DAK's integration graph describes specific producer/consumer interfaces.

For example, Pytyliki and OPlague project contracts describe peer-mesh interfaces as implemented, while their SAM adapter manifests still say `shared-contract-consumer-pending`. These statements can both be true if the peer mesh and SAM adapter are distinct edges, but the manifests do not make that distinction explicit.

A sharper contradiction exists for Kaskad: the Reaper portfolio registry marks the relationship `optional_not_enabled`, while Kaskad's component manifest lists `reaper.control-plane` in `requires`. The intended optionality must be reconciled in the component contract and tests.

Other shape gaps: VentuSample has a component manifest but no `.ecosystem/adapter.json`; Kungen has an adapter but lacks the same component/hierarchy manifest set used by several peers; SAM and Potreby use their own registry/launch manifests instead. These differences are not automatically defects, but they require a documented profile per repository type.

## 7. Potreby source and application drift

Potreby is a separately visible upstream repository and also has a Duck-owned integration tree and Illidia entry. The source-reference design is sensible: the [external source reference](https://github.com/Ivan-VHS/DAK/blob/main/federation/potreby-source.v1.json) pins the upstream v0.4.0 source and disables automatic checkout, build and execution; the [Illidia entry](https://github.com/Ivan-VHS/DAK/blob/main/apps/potreby/illidia-entry.v1.json) points to a user-space application package.

The current descriptors nevertheless disagree on product facts:

- Upstream Potreby README says 14 named fighters.
- Upstream `duckos.app.v1.json` says roster 16.
- Its candidate asset manifest declares 15 selectable roster slots and marks the candidate assets as not runtime-approved.
- DAK's owned `projects/potreby/README.md` describes 15 selectable fighters.
- DAK's `DAK_INTEGRATION.md` still describes the runnable baseline as 0.2.0-recovered and the 0.5.0-alpha source as unavailable, while the external source reference points at v0.4.0.

These are source-of-truth and migration-status conflicts. Reconcile the canonical roster and source version from code and approved assets first; then update the upstream documentation, `duckos.app.v1.json`, DAK-owned integration notes and Illidia/package metadata together. Do not promote candidate artwork to runtime assets merely to make the numbers match.

## 8. Recommended architecture by integration layer

| Layer | Canonical responsibility | Required machine check |
|---|---|---|
| Identity and provenance | Repository ID, owner, canonical URL, license, immutable source ref | Unique project identity; pin and source digest resolve |
| Ownership | One domain owner and explicit consumers | No silent ownership transfer or duplicate authority |
| Contracts | Versioned JSON/schema, C ABI, Reaper policy contract | Schema validation and compatibility tests |
| Build and test | Local build systems; shared CI only for common behavior | Reproducible clean checkout and actual build/test results |
| Runtime | Explicit subprocess, trusted FFI, local IPC or file exchange | Capability checks, bounded inputs, cancellation and stable errors |
| Data and evidence | Project-owned state and versioned reports | Provenance, deterministic fields, size limits and redaction |
| Desktop/app integration | Mora workbench and Illidia launch manifests | Explicit user launch, path confinement, no automatic execution |
| Security | Duck-issued capability and project-specific trust boundary | Deny by default; no ambient privilege |
| Governance | Reaper contract authority and SAM merge policy | Required checks, review policy, idempotent actuator |
| Release and update | Independent release cadence and pinned composition | Compatibility matrix, rollback and deliberate pin refresh |

A healthy dependency direction is inward toward stable contracts and outward through adapters. Reaper must not absorb each project's domain implementation; Duck must not load workbench code into the kernel; SAM must not bypass GitHub; and no repository may silently execute another repository's artifacts.

## 9. Prioritized corrective work

### P0 — restore one truthful DAK federation graph

1. Select Model A or Model B above after mapping all CMake, Mora, release, script and workflow consumers.
2. Align `.gitmodules`, `federation/repositories.v1.json`, `federation/integration-graph.v1.json`, the validator, tests and the federation documentation in one coordinated PR.
3. Require a fresh clone with recursive submodules, exact pin verification and all federation tests.
4. Keep automatic checkout/build/execute disabled until each imported workload has its own approval and security gate.

### P0 — reconcile Potreby's canonical source facts

1. Read the actual upstream roster and candidate-asset approval state.
2. Choose one canonical roster count and one source-version record.
3. Update the upstream and Duck-owned manifests/docs with an explicit provenance relation.
4. Run upstream Potreby tests and Duck integration tests independently.

### P1 — normalize portfolio and adapter registries

1. Define whether SAM's matrix is a complete portfolio index or only the set of SAM control-plane adapters; encode the scope in its schema and documentation.
2. Reconcile Potreby, Ynifed and MEMENTO as visible, unavailable or out-of-scope records; never infer deletion from connector absence.
3. Separate project capability status, SAM-adapter status, Reaper component dependency and runtime interface maturity.
4. Correct Kaskad's optionality contract and document VentuSample/Kungen's repository-specific manifest profiles.
5. Generate reciprocal links from one registry so that each producer and consumer points to the same contract, version and evidence.

### P2 — automate integrity and reduce drift safely

1. Add a cross-repository integrity check for internal path targets, repository identity, declared source pins, submodule topology, schema references and reciprocal producer/consumer edges.
2. Generate a dependency graph and a per-edge evidence record from canonical manifests.
3. Classify identical file groups as canonical shared baseline, generated copy, vendor/license asset or independent local implementation.
4. Consolidate only the genuinely common workflow logic into reusable workflows; preserve per-repository build/test policy and branch protection.
5. Run scheduled drift reports, but keep pin changes and destructive cleanup review-gated.

## 10. Files inspected as primary evidence

- Reaper: `.architecture/ecosystem-repository-registry.v1.json`, `ecosystem/repository_registry.v1.rpr`, registry schema/workflow, `.architecture/backend-federation.v1.json`, `docs/ECOSYSTEM_REPOSITORY_INTEGRATION_V1.md`.
- DAK: `.gitmodules`, `federation/repositories.v1.json`, `federation/integration-graph.v1.json`, `federation/potreby-source.v1.json`, `federation/mora-workbenches.v1.json`, `apps/potreby/illidia-entry.v1.json`, `tools/federate_repositories.py`, `tests/test_repository_federation.py`, `schemas/repository-federation.v1.schema.json`, `.github/workflows/repository-federation.yml`, `docs/REPOSITORY_FEDERATION.md`, `docs/ECOSYSTEM_INTEGRATION.md`.
- Project contracts and boundary documents: Pytyliki, Reaper, OPlague, VentuSample, Duck/DAK, Kaskad, Kungen, SAM and Potreby.
- Root README link sets and repository recursive Git trees for all nine connected repositories.

**Verification status:** tree enumeration, root README link resolution, duplicate-blob comparison and manifest/topology inspection completed. No repository-wide build, all-source static analysis, full test matrix or merge is claimed by this audit.
