# Reaper ecosystem repository federation v1

**Language owner:** Reaper  
**Scope:** the nine peer repositories available in the Ivan-VHS workspace  
**Implementation:** nine Reaper modules, five domain systems per module, one versioned federation registry  
**Coverage:** 45 Reaper reference-runtime systems  
**Branch baseline:** peer revision pins are recorded in `ecosystem/repository_federation.v2.json`

## Purpose

Reaper is the common language, contract and planning layer for the repository ecosystem. It does not absorb specialist applications, copy their engines, or turn the language runtime into a privileged repository agent. Each peer remains authoritative for its own domain. Reaper supplies typed-by-contract, bounded reference-runtime operations that validate records, compute deterministic projections and prepare explicit plans.

The current increment adds **five domain systems for each of nine peer repositories**. The count is exact: 9 × 5 = 45. The module boundaries allow later versioned expansions up to the requested 86 systems per repository without changing the v2 registry contract.

## Repository-to-Reaper map

| Peer repository | Reaper module | Five systems |
|---|---|---|
| Pytyliki | `ecosystem/pytyliki.rpr` | Processor profile validation; bounded measurement planner; measurement evidence validator; memory-budget admission; C ABI version compatibility |
| OPlague | `ecosystem/oplague.rpr` | Device fact validation; UDRV package manifest validation; exact hardware-ID matching; signature-metadata validation; read-only inspection planning |
| VentuSample | `ecosystem/ventusample.rpr` | Session validation; musical timebase validation; PCM pack validation; four-slice frame planner; audio analysis envelope validation |
| Duck platform (repository `Ivan-VHS/DAK`) | `ecosystem/duck.rpr` | Boot contract validation; service dependency ordering; scoped capability request validation; update evidence gate; read-only hardware snapshot validation |
| Kaskad | `ecosystem/kaskad.rpr` | Base-1000 group validation; exact bounded K3 addition; claim ledger validation; finite experiment validation; proof-result admission |
| Ynifed | `ecosystem/ynifed.rpr` | Decision record validation; YNI graph validation; bounded read-oriented NQL plan; typed YNQ record validation; strict proof admission |
| MEMENTO | `ecosystem/memento.rpr` | RIFT sticker validation; lifecycle transition gate; explicit-time notification projection; workspace validation; stale-safe restore guard |
| SAM | `ecosystem/sam.rpr` | Repository manifest validation; successful check-run gate; exact-head PR eligibility; dependency impact ordering; squash auto-merge plan |
| KUNGEN | `ecosystem/kungen.rpr` | Technique metadata; catalogue integrity; practice journal validation; safeguarding gate; source-reference validation |

## Entry points

The module API and metadata registry are kept separate:

- `backend/repository_federation.v2.rpr` imports all nine peers, exposes their five-system catalogs, validates unique identities and creates plan-only integration requests.
- `ecosystem/repository_federation.v2.json` is the machine-readable repository, revision-pin, system-ID and ownership manifest.
- `examples/ecosystem_federation_smoke.rpr` imports every peer module and exercises all 45 systems through positive and negative cases.
- `tests/test_repository_federation.py` checks repository and system counts, path coverage and the effect-boundary statements.

Run from the Reaper repository root:

```sh
python -m reaper --check examples/ecosystem_federation_smoke.rpr
python -m reaper examples/ecosystem_federation_smoke.rpr
python -m unittest tests.test_repository_federation -v
```

A passing source check establishes parsing and semantic validation for the invoked reference-language slice. The smoke program additionally establishes the behavior of the exercised calls in the Python reference runtime. It does not establish native C17 backend parity.

## Domain ownership and operation boundaries

**Pytyliki** remains the source of CPU identity, processor inventory, bounded benchmark execution and hardware-specific native mechanisms. Reaper validates profiles, measurement settings and ABI versions; it does not tune clocks, change affinity or access registers.

**OPlague** remains the source of local device inventory and bounded driver-package evidence. Reaper validates metadata and prepares read-only inspection plans. Signature metadata is not cryptographic verification, and a matching hardware identifier is not a compatibility certification.

**VentuSample** remains the audio workstation and owner of offline sample generation, DSP, musical export and audio files. Reaper validates deterministic session/timebase/pack contracts and plans slice boundaries. Reaper does not render, play, capture or own audio kernels.

**Duck** remains the platform and operating-system owner. Reaper validates boot metadata, service graphs, capability requests and update evidence. Actual syscalls, kernel operations, update transactions, package installation and device access remain with a separately authorized Duck host adapter.

**Kaskad** remains the canonical owner of finite K3 definitions and mathematical research records. The Reaper addition performs exact finite radix-1000 addition over least-significant-first coefficient arrays and checks evidence linkage. A calculated value is not a proof of a conjecture.

**Ynifed** remains the owner of its decision archive, YNI federation language, Ynifed Data Language and proof prototype. Reaper's Nexus layer validates the declared graph, NQL plan and typed record shape. It does not replace Ynifed storage, proof execution or native parsers.

**MEMENTO** remains the owner of RIFT state, persistence, Capsule snapshots and recovery. Reaper uses explicit timestamps and revisions; no hidden clock, notification delivery or persistent mutation is introduced.

**SAM** remains the fleet control plane. Reaper checks manifests, gates and dependency order, then produces a plan-only squash auto-merge request. It does not call GitHub, bypass review, create approvals or merge a pull request.

**KUNGEN** remains the owner of karate learning content and practice records. Reaper structures metadata and enforces a conservative safeguarding gate. Contact or high-risk practice requires consent, appropriate space and qualified supervision; a textual record is not a training qualification.

## Version pins

Each peer row records an immutable baseline revision observed while preparing this integration. The pins provide reproducible provenance for the compatibility snapshot; they do not automatically vendor peer source or guarantee that a newer peer revision is compatible. Updating a pin must be a reviewed contract change with that peer's tests and implementation boundaries rechecked.

## Maturity model

The five systems in each module are Reaper-authored reference-runtime contracts and deterministic in-memory operations. The machine registry records existing interoperability maturity separately for each peer. Do not promote a contract-only adapter to a live integration until the reciprocal provider/consumer implementation, exact ABI or wire schema, positive and negative tests, source-revision pin and CI evidence all exist.

The following capabilities remain outside this increment: remote repository crawling, GitHub API mutation, peer-source synchronization, dynamic module loading, native backend parity for every Reaper construct, audio rendering, driver manipulation, kernel execution, persistent storage and cryptographic signing/verification.

## Acceptance rule

An ecosystem system is called verified only when all of the following hold:

1. Its `.rpr` module passes Reaper check and reference-runtime execution.
2. Both valid and invalid inputs are exercised by the smoke suite.
3. Its peer contract ID, owner, revision pin and boundary are listed in the machine registry.
4. Peer-native tests remain independently green for the relevant product.
5. Any external side effect is handled by the peer's own separately authorized adapter.
