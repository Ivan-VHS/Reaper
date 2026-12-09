# Ivan-VHS six-repository federation v1

**Status:** proposed Reaper-native federation contract; adoption across peer repositories is staged.  
**Canonical coordinator language:** Reaper (.rpr).  
**Repositories in scope:** DAK, Reaper, Pytyliki, OPlague, VentuSample and Kaskad.

> **Scope note — 2026-12-09:** This is a deliberately bounded six-repository v1 federation subgraph, not a complete inventory of the linked GitHub account. The current account inventory contains eight repositories. Ynifed and MEMENTO are not participants in this v1 topology; adding either requires a versioned v2 contract, explicit ownership/edge definitions, updated machine-readable manifests and new conformance fixtures. Do not change the 30-edge v1 graph in place.

## 1. Purpose

This contract consolidates repository identity, inter-repository relationships, compatibility boundaries, synchronization policy and release gates into one inspectable model.

It covers each repository as a whole: source, modules, tests, documentation, schemas, resources, build configuration, CI/CD, release metadata and governance files.

**Federation does not mean flattening the repositories into one codebase.** Every project keeps its own Git history, ownership, language, release cadence, tests and internal architecture. The shared layer standardizes interfaces and coordination; it does not impose a common runtime.

## 2. Six independent projects

| Stable ID | Repository | Ownership boundary |
|---|---|---|
| `dak` | [Ivan-VHS/DAK](https://github.com/Ivan-VHS/DAK) | Duck OS product and platform (DAK is the repository identity); kernel and user space remain separated |
| `reaper` | [Ivan-VHS/Reaper](https://github.com/Ivan-VHS/Reaper) | Systems language, compiler/toolchain contracts and federation policy |
| `pytyliki` | [Ivan-VHS/Pytyliki](https://github.com/Ivan-VHS/Pytyliki) | Native C11 systems workstation and bounded read-only diagnostics |
| `oplague` | [Ivan-VHS/OPlague](https://github.com/Ivan-VHS/OPlague) | Read-only device/driver inventory and evidence |
| `ventusample` | [Ivan-VHS/VentuSample](https://github.com/Ivan-VHS/VentuSample) | Independent C++20 offline audio/DSP workstation |
| `kaskad` | [Ivan-VHS/Kaskad](https://github.com/Ivan-VHS/Kaskad) | Mathematical research corpus; cross-repository relations are mathematical only |

Reaper is the **coordination language**, not a central executable gateway. Its federation program uses local, bounded language operations and does not gain network, GitHub, filesystem, kernel, device or credential authority.

## 3. Directed peer graph

For six repositories, the complete directed graph without self-edges contains:

`n(n-1) = 6(6-1) = 30` directed peer relationships.

Each repository also retains one local self-contract. Self-contracts describe internal responsibility; they are not peer dependencies.

| Source ↓ / Target → | DAK | Reaper | Pytyliki | OPlague | VentuSample | Kaskad |
|---|---|---|---|---|---|---|
| **DAK** | — | partial | n/a | n/a | n/a | n/a |
| **Reaper** | planned | — | implemented | implemented | planned | planned |
| **Pytyliki** | source-pinned | implemented | — | implemented | n/a | n/a |
| **OPlague** | partial | implemented | implemented | — | n/a | n/a |
| **VentuSample** | source-pinned | specified-only | n/a | n/a | — | n/a |
| **Kaskad** | n/a | planned | n/a | n/a | n/a | — |

The Reaper source file `federation/ivan-vhs-six-repo.v1.rpr` contains the complete pair list and checks that all 30 ordered pairs are present exactly once, the status distribution is consistent, and the release-gate list is complete.

### Maturity meanings

| Status | Meaning |
|---|---|
| `implemented` | A concrete interface exists in source and has implementation evidence |
| `partial` | A producer/adapter exists, but a migration, trust boundary or end-to-end consumer remains incomplete |
| `source_pinned_only` | The source is pinned by an exact commit; this is not runtime integration |
| `specified_only` | An interface or producer schema is documented, but a complete consumer path is not implemented |
| `planned` | A future contract direction; no current integration is claimed |
| `not_applicable` | No direct peer interface is required; absence of coupling is intentional |

The current distribution is 6 implemented, 2 partial, 2 source-pinned-only, 1 specified-only, 4 planned and 15 not-applicable edges. A planned or not-applicable edge must never be treated as an installed dependency.

## 4. Existing evidence and migration findings

The current federation files do not yet describe one consistent six-repository graph:

- Reaper, Pytyliki, OPlague and VentuSample carry OCTA-8 profiles whose base mesh contains four projects.
- DAK's `federation/integration-graph.v1.json` lists DAK as the host but only four peer projects, and its repository pin list does not include Kaskad.
- The mirrored OCTA-8 files disagree on the maturity of the VentuSample-to-Reaper pack path. This design marks it `specified_only` until a Reaper-side consumer is demonstrated.
- Existing DAK contracts still contain the legacy `DAK` / `dak.*` namespace. The DAK-to-Reaper inventory edge remains `partial` until the canonical DAK namespace is propagated with compatibility evidence.
- Kaskad's project contract explicitly limits cross-repository relationships to mathematics. Its proposed Reaper relationship is therefore an exchange of mathematical artifacts only—not a software, build, runtime or hardware dependency.

These differences must be resolved through focused, reviewable changes. This contract does not silently rewrite the historical manifests or claim that their consumers have already migrated.

## 5. Dependency and compatibility rules

1. Every peer interface has a stable identifier, explicit direction, transport, schema/ABI version, maturity status and owner.
2. JSON interchange is bounded, versioned, validated and provenance-aware.
3. Native ABI loading is caller-selected, version-checked and limited to trusted libraries. No ambient library discovery.
4. DAK kernel code never loads peer application code. Imported applications stay in user space.
5. Pytyliki and OPlague hardware/driver inspection remains read-only. No firmware, driver, clock, voltage or device mutation through federation.
6. VentuSample remains offline-first. Real-time audio or device access needs a separate reviewed service contract.
7. Kaskad remains mathematics-first. Computation and exported artifacts do not replace mathematical proof.
8. An edge marked `planned`, `specified_only` or `source_pinned_only` is not a runtime dependency.
9. No repository is required to depend on every other repository. `not_applicable` is an intentional architecture decision, not a defect.
10. No source tree is copied or flattened to simulate integration. Preserve upstream Git history, licenses and provenance.

## 6. Synchronization model

Synchronization means **contract and release-state synchronization**, not forcing every branch to the same commit.

- Use stable repository IDs and a common contract version.
- Record exact source commit SHAs in release snapshots and DAK submodule pins. Never use floating `main` references for reproducible releases.
- Change an interface through a producer/consumer compatibility update and a reviewable PR.
- Run the producer's local CI and all affected consumer contract tests before advancing pins.
- Keep unrelated repositories independently releasable.
- Coordinate versions only when a shared interface or release train requires it.
- Treat source availability, interface implementation, consumer adoption and release inclusion as separate states.

A source pin proves which source was selected; it does not prove that it builds, is trusted, is integrated or ships in a release.

## 7. Release lifecycle

Release readiness is conjunctive:

`READY = CI ∧ CONTRACTS ∧ BUILD ∧ CROSS_REPO_TESTS ∧ SECURITY ∧ PROVENANCE ∧ REVIEW ∧ BRANCH_PROTECTION`

The required sequence is:

1. Resolve exact source commits and dependency pins.
2. Validate repository contracts, schemas and interface versions.
3. Check dependency direction, compatibility and cycle constraints.
4. Run each affected repository's build and test suites.
5. Run producer/consumer contract tests for every changed edge.
6. Verify license notices, provenance, security checks and release contents.
7. Verify deterministic artifacts and record checksums.
8. Obtain an independent review approval.
9. Enable auto-merge only after all mandatory checks pass and protected-branch rules are satisfied.
10. Publish the versioned release/tag and verify the final artifact against its source snapshot.

Auto-merge is a guarded final transition, not a substitute for review. Never bypass branch protection, required approvals, failed checks or unresolved merge conflicts. Never force-push to `main` to make the release green.

Each repository may release independently. A coordinated ecosystem release is a manifest of compatible, exact commit pins—not a requirement that all six projects share one version number.

## 8. GitHub Actions and Reaper responsibilities

GitHub Actions remains the event and CI execution host. It starts checks, collects status, and performs repository operations under the repository's configured permissions.

Reaper owns the declarative policy model and local validation of the federation graph and release predicates. It does **not** call GitHub APIs or acquire ambient network/filesystem authority. Any future host integration must be an explicit, versioned capability with bounded inputs, audit evidence and a separately reviewed trust boundary.

The CI job for this change checks and executes the Reaper program using the retained compatibility/reference harness. That verifies the supported Reaper source slice; it is not evidence of native C17 backend parity.

## 9. Verification

From the Reaper repository root:

```sh
python -m reaper --check federation/ivan-vhs-six-repo.v1.rpr
python -m reaper federation/ivan-vhs-six-repo.v1.rpr
```

Expected output:

```text
IVAN_VHS_FEDERATION_V1:PASS
```

The source-level verifier checks:
- exactly six stable project IDs;
- exactly 30 directed non-self peer links;
- presence of every ordered pair exactly once;
- the declared distribution of maturity statuses;
- transport/maturity consistency (a Git source pin is not an implemented interface);
- the Kaskad boundary: mathematical-artifact edges only, otherwise explicitly not-applicable;
- positive and negative compatibility cases for those boundary rules;
- ten required release gates.

The verifier does not query GitHub or prove that a planned/partial edge has become implemented. Those claims still require source, tests, CI and review evidence from the participating repositories.
