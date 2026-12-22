# Portfolio Application Routing v1

**Status:** canonical ownership and API-routing map, not proof that every route is executable.  
**Authority:** `.architecture/ecosystem-repository-registry.v1.json` and `docs/ECOSYSTEM_REPOSITORY_INTEGRATION_V1.md`.  
**Machine-readable map:** `federation/portfolio-application-routing.v1.json`.

## Goal

Every first-party capability has one canonical repository owner and one primary application surface. Existing function, type, file-format and ABI names are preserved. Legacy callers use compatibility adapters while migration is in progress. Mora remains DAK's shell and launcher; it does not become a second implementation of the workbenches it opens.

## Application ownership

| Repository | Application | Main application surface |
|---|---|---|
| Pytyliki | Pytyliki Workbench | `desktop/pytyliki_desktop.py` |
| Reaper | Reaper Studio | `applications/studio_experience/main.rpr` |
| OPlague | OPlague Workbench | `apps/desktop/src/main.rs` |
| VentuSample | VentuSample Workstation | `src/main.cpp` |
| DAK | Mora | `desktop-native/src/blackline_shell.cpp` |
| Kaskad | Kaskad Workbench | `native/studio/src/studio_main.c` |
| Ynifed | Ynifed Workbench | `desktop/ynifed_desktop.py` |
| MEMENTO | MEMENTO Desktop | `apps/desktop/src/main.cpp` |
| SAM | Gatehouse | `cmd/mq-orchestrator/main.go` |
| Kungen | Kungen Handbook | `mkdocs.yml` |

The machine-readable map records six systems per repository, their existing evidence paths and one proposed application-level operation name for each. These operation names are **routing targets**, not claims that matching exported functions already exist. The actual source symbol and its native implementation remain authoritative until a tested adapter is added.

## Ownership and function routing

| Repository | Owned application modules |
|---|---|
| Pytyliki | Host Atlas, Probe, Gauge, Runbook, Receipt, Compare |
| Reaper | Flow Frontend, Meaning & Types, FlowIR & Verifier, Effect Gate, Lowering & Target Packs, Studio & Tooling |
| OPlague | Device Graph, Package Lens, Match Desk, Driver Plan, Privilege Broker, Recovery & Change Receipt |
| VentuSample | Crate, Chop Desk, Pocket Engine, Tone Lab, Route Graph, Print, Meter & Receipt |
| DAK | Boot & Platform, Kernel Core, Memory & Execution, DABI64 & Capability Authority, Device Fabric & Service Yard, Mora Session & Application Bridge |
| Kaskad | Foundation Book, Claim Ledger, Proof Desk, Finite Lab, Counterexample Atlas, Review Frontier & Publication Press |
| Ynifed | Decision Ledger, Alternative & Evidence Graph, YNI Federation, YNQ Query Surface, Archive Capsule, Review & Federation Integration |
| MEMENTO | Inbox, RIFT Record, Thread Graph, Timeline & Nudge, Capsule Store, Workbench & Lens |
| SAM | Intake, Merge Gate, Change Graph, Queue Planner, GitHub Actuator, Decision Receipt & Conformance |
| Kungen | Kihon & Technique Atlas, Kata Library, Bunkai Study, Renkei Grammar, Ido/Ukemi & Partner Safety, Practice/Shinsa & Governance |

## Legacy code and portable assets

1. First-party domain code is placed in the repository that owns that domain and called from its primary app.
2. Shared language semantics, typed cross-domain contracts, effect policy and orchestration belong to Reaper. A contract does not transfer ownership of domain implementation.
3. Native host mechanisms belong to Pytyliki when they are bounded, reusable processor/measurement mechanisms. DAK retains kernel, IPC, storage, device authority and OS lifecycle.
4. Audio, DSP, sample generation and rendering belong only to VentuSample. Other repos may call versioned adapters but must not host shadow audio implementations.
5. Device/package inspection and reviewed device changes belong to OPlague; DAK remains the OS and capability authority.
6. Decision rationale, alternatives, provenance and supersession history belong in Ynifed records. Executable code and product data stay in their owner repositories.
7. Mathematical definitions, proofs, claims and counterexamples stay Kaskad-owned. Computation can add evidence; it cannot silently promote a conjecture to a theorem.
8. Tasks, memos, alerts, RIFT history and local persistence stay MEMENTO-owned, not duplicated into Ynifed.
9. Merge eligibility, queue planning, GitHub actuator and decision receipts stay SAM-owned. A host auto-merge request never bypasses GitHub checks, review or branch protection.
10. Curriculum, attribution, technique and partner-practice safety stay Kungen-owned; Kungen is a handbook, not a runtime workbench.

### DAK distribution snapshots

The DAK paths `projects/reaper`, `projects/pytyliki`, `projects/oplague` and `projects/ventusample` are distribution/build snapshots, not competing canonical codebases. Each snapshot must be traceable to its owner-repository revision, license, build recipe and test receipt. Do not delete or silently replace snapshots until the package pipeline can regenerate them from a pinned owner revision.

## Integration gates

- The owning app calls the real domain API; no parallel copy is introduced in the UI.
- A route is not implemented merely because a descriptor, manifest or function name exists.
- Every relocated symbol keeps its old public name or receives a compatibility shim; serialized formats and ABIs remain compatible.
- Apps expose loading, empty, success, failure, denied, cancellation and recovery states as appropriate.
- Build/tests run in the source-owning repository. Cross-repository tests verify adapter contracts and provenance.
- Mora launches only packages with validated manifest, host target, fixed args, package-contained entrypoint, integrity and publisher provenance.
- Maturity is promoted only from positive, negative, boundary and failure-path test evidence.

## Limits found during inventory

- DAK's launcher catalogue currently lists four portfolio workbenches plus Potreby. The launcher requires a built entrypoint inside the installed package; a repository descriptor alone does not make an app launchable.
- Kaskad, Ynifed, MEMENTO, SAM and Kungen already have Mora workbench descriptors, but they declare `specified` / `not_run` and panel-only or read-only surfaces. This is not proof of native Mora runtime integration.
- The current Mora workbench schema's `kind` enumeration does not yet represent every product class (language IDE, hardware workbench and audio workstation). Extend it with compatibility tests before claiming a common executable descriptor.
- Ynifed's Nexus source is currently a catalogue preview, not a complete desktop decision environment. Gatehouse is currently a CLI policy prototype, not a production dashboard/controller.
- Reaper's mixed-language legacy source inventory must be migrated file by file. Do not bulk-convert everything to `.rpr`; preserve the implementation language appropriate to each native boundary.

## Migration sequence

1. Freeze current ownership; record source commit, blob hash, license and test baseline for each transfer candidate.
2. Classify files as domain source, adapter, shared contract, vendor, generated output, fixture or documentation.
3. Move/refactor first-party domain code only into its canonical owner; keep public names and add compatibility shims.
4. Wire each module into its owning application via the native domain API.
5. Add focused positive, negative, boundary and recovery tests; run the owning build and record outcomes.
6. Rebuild DAK distribution snapshots from pinned owner revisions and verify package provenance.
7. Record portfolio decisions and source evidence in Ynifed; publish focused PRs per owner repository.
