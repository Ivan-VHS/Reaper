# Reaper Ecosystem Synthesis v1

**Snapshot:** 11 December 2026  
**Registry:** `language/ecosystem-synthesis.v1.json`  
**Planner:** `reaper.ecosystem_synthesis`  
**Native gate:** `reaper_federation_gate` (C17)

## What this adds

Ecosystem Synthesis is a Reaper-owned layer for converting the nine connected Ivan-VHS repositories into new, composable engineering ideas. It is not a source-code vacuum: each repository remains authoritative for its own domain implementation, public interface, numerical behavior and release evidence. Reaper owns the common semantic plan, typed workflow and admission contract.

The first synthesis release introduces six design patterns:

1. **Proof-Carrying Change Fabric** combines Reaper semantic lineage, Kaskad proof frontiers, Ynifed decision revisions and SAM's fail-closed merge gate. The output is an attributable change dossier, not an automatic merge.
2. **Capability-Aware Execution Weave** combines Reaper effect policy, DAK capability enforcement, Pytyliki host/resource evidence and OPlague read-only inspection. A host fact is never treated as an authorization grant.
3. **Deterministic Media Graph** combines Reaper's content-addressed semantic DAG, VentuSample seeded offline DSP/timebase, Kaskad exact finite checks and MEMENTO local session lifecycle. Real-time audio is outside this contract.
4. **Repository Impact Atlas** combines Reaper semantic impact, Ynifed repository edges, SAM CI/review requirements and MEMENTO rollout records. It proposes rollout order but does not push or merge.
5. **Native Evidence Bench** combines bounded Pytyliki measurements, OPlague device/package evidence, DAK boot audit metadata, Reaper evidence envelopes and Kaskad reference calculations. It preserves provenance and separates observations from interpretation.
6. **Local-First Operational Memory** combines MEMENTO RIFT lifecycle, Ynifed decisions, Reaper workflow contracts and SAM status observations. Local persistence does not imply cloud synchronization or external writes.

## Repository ownership

| Repository | Synthesis contribution | Boundary retained |
|---|---|---|
| Reaper | Canonical syntax, semantic graph, typed IR, effects, orchestration and evidence plans | Reaper remains the only new general-purpose language surface |
| DAK | Kernel, boot, process, device, DABI64 and capability enforcement contracts | DAK owns OS-specific behavior and kernel code |
| Pytyliki | Native C11 primitives, processor profile, bounded measurement, ABI and host evidence | Native mechanisms remain bounded and read-only unless a separate contract says otherwise |
| OPlague | Device inventory, package parsing, signatures and inspection evidence | Read-only inspection; never install or load a driver |
| VentuSample | Seeded offline generation, DSP, musical coordinates and media manifests | Offline render is not a real-time driver or DAW callback guarantee |
| Kaskad | Exact finite arithmetic, proof obligations, counterexamples and research ledger | A finite calculation is not proof of an open mathematical claim |
| Ynifed | Repository graph, decision alternatives, revisions and durable rationale | Supporting archive and host adapter, not a fifth executable language |
| MEMENTO | Typed RIFT records, local persistence, lifecycle and projections | Local-first; no implied cloud sync |
| SAM | CI/review eligibility, queue policy and audit model | Fail closed; verified adapter requests auto-merge, never bypasses GitHub controls |

The registry's path anchors are navigation pointers selected from repository trees and inspected source contracts. They are not a claim that every source file has been imported or line-by-line reviewed. The historical eight-repository language-unification v1 remains unchanged; this release adds a distinct nine-repository synthesis snapshot including SAM.

## Planner usage

```python
from reaper.ecosystem_synthesis import build_synthesis_plan, rank_synthesis_patterns

plan = build_synthesis_plan("capability-aware-execution")
print(plan["plan_digest"])
print(plan["execution"]["admitted"])  # False

for candidate in rank_synthesis_patterns(["dak", "pytyliki", "oplague"]):
    print(candidate["id"], candidate["overlap"])
```

The plan digest is SHA-256 over canonical JSON. The plan contains participant ownership, the composition idea, outputs and acceptance gates. It is deterministic for a fixed registry and pattern ID. It does not load source code or call peer repositories.

## Native federation admission gate

`include/reaper/federation_gate.h` and `src/federation_gate.c` provide a bounded C17 metadata gate. It validates repository identity, a normalized relative source path, a SHA-256-shaped contract digest, exact adapter/contract version equality, recognized evidence flags and explicit effect grants.

Execution admission is false unless all six evidence classes are present: schema validated; adapter available; conformance passed; sandbox confirmed; runtime smoke passed; and explicit consent recorded.

Requested effects must be a subset of granted effects. Unknown evidence/effect bits, malformed identities, path traversal, missing evidence, missing grants and version mismatches fail closed. The gate only evaluates supplied metadata. It does not verify signatures, execute adapters, create a sandbox, ask for consent, access hardware, access a filesystem, or enforce kernel capabilities. Those facts must come from independently verified owners and host services.

## Maturity model

All six patterns begin as **design seeds**. Promotion requires owner-specific adapters, source maps and diagnostics where applicable, a versioned cross-module contract, positive and negative conformance cases, sandbox qualification, runtime smoke evidence, explicit capability grants, provenance, and test results from the owning repository. Cataloguing a capability is not equivalent to implementing it.

## Known limits

The inventory is grounded in all nine repository roots, README capability summaries, owner policy documents and selected source/contract anchors. It is not a complete line-by-line ingest of every file. The connected GitHub fetch capability rejected the `/languages` endpoint, so current GitHub Linguist language-byte counts are not included. No DAK kernel boot, physical hardware, driver mutation, real-time audio, cross-repository build or adapter execution is claimed by this release.
