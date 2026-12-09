# Eight-repository mesh participation: Reaper

**Local owner:** Flow-first systems language, semantic core, compiler/runtime contracts and developer tooling.  
**Canonical mesh index:** [DAK federation registry](https://github.com/Ivan-VHS/DAK/blob/main/federation/ivan-vhs-ecosystem-mesh.v1.json).  
**Local machine-readable profile:** `federation/ivan-vhs-ecosystem-mesh-peer.v1.json`.

## Ownership

Reaper owns its source syntax, semantics, conformance corpus, compiler/runtime and language tooling.

## Exported capabilities

- `reaper.semantic-core` — Normative language semantics and supported source forms (owner reference: `docs/REAPER_SEMANTIC_CORE_V1.md`).
- `reaper.diagnostics` — Structured source-aware diagnostics and developer-tool contracts (owner reference: `docs/ARCHITECTURE.md`).
- `reaper.backend-profile` — Backend capability and conformance scope; partial backends remain explicitly partial (owner reference: `docs/COMPILER_PIPELINE_V1.md`).

## Reciprocal peer links

| Peer | This repository may provide | This repository may receive | Channel | Status |
|---|---|---|---|---|
| dak | Language semantic contracts, diagnostics and explicitly invoked developer tools | Host target/profile and user-space capability boundary | Pinned source + local user-space handoff | Specified; runtime not certified |
| pytyliki | Semantic/diagnostic contract references for supported source slices | Processor-target profiles and native ABI evidence | Versioned contracts + C ABI | Specified; runtime not certified |
| oplague | Typed read-only inspection policies and parser/diagnostic references | Device/package evidence records for policy review | Reaper source contract + versioned report | Specified; runtime not certified |
| ventusample | Typed metadata/contract references for supported audio-script slices | Deterministic render fixtures and pack-manifest examples | Versioned artifact exchange | Specified; runtime not certified |
| kaskad | Semantic definitions, IR models and explicit proof obligations | Claim references, mathematical preconditions and reference vectors | Typed research/evidence references | Specified; runtime not certified |
| ynifed | Source spans, diagnostic IDs and change-context references | Decision snapshots, alternatives and accepted rationale | Local source binding | Specified; runtime not certified |
| memento | Source-linked task references and validation outcomes | User-created reminder/task projections and status references | Local artifact/panel handoff | Specified; runtime not certified |

## Required boundaries

- This repository remains authoritative for its own source code, schemas, tests, data and release.
- A peer may consume only the published contract/artifact, not private implementation state.
- Every runtime connection requires an owner-side adapter, a consumer-side adapter and exact-revision conformance evidence.
- No peer code is loaded or executed implicitly. Local tools are invoked only through their documented user-space boundary.
- Hardware/device operations remain read-only unless a separate owner-reviewed contract explicitly states otherwise.
- Audio generation and DSP implementation are owned only by VentuSample.
- Kaskad retains exclusive authority over mathematical definitions, proofs, claim identifiers and evidence classifications.
- User-owned state changes require an explicit gesture, validation and a recovery receipt.

## Verification status

This page and its JSON profile describe the intended exchange surface. They do not prove that all seven peer adapters or the corresponding runtime paths are implemented. The machine-readable profile deliberately records `specified_not_runtime_certified`. Do not advertise a link as operational until producer and consumer tests pass on exact pinned revisions.

**Integration principle:** exchange useful capabilities; never exchange ownership or implicit authority.
