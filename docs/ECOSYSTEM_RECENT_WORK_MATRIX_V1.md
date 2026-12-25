# Recent ecosystem work matrix v1

**Snapshot:** 2 December 2026  
**Purpose:** a cross-repository index of the recent workstreams visible in the current repository state. This is a coordination map, not a claim that every linked PR has merged.

The four repositories share contracts but retain distinct implementation ownership. PRs below remain separate review units. Draft PRs are explicitly marked; open does not mean implemented or accepted.

## 1. Coordinated workstreams

| Workstream | Reaper | Pytyliki | VentuSample | OPlague | Integration boundary |
|---|---|---|---|---|---|
| PulseDSL / RT boundary | [#517](https://github.com/Ivan-VHS/Reaper/pull/517) | [#396](https://github.com/Ivan-VHS/Pytyliki/pull/396) | [#246](https://github.com/Ivan-VHS/VentuSample/pull/246) | [#282](https://github.com/Ivan-VHS/OPlague/pull/282) | Reaper defines profile and plan; Pytyliki validates native descriptors; Ventu contributes fixed SPSC/xrun primitives; OPlague supplies evidence and a separately admitted Windows operation executor |
| Typed project hierarchy, identifiers and references | [#513](https://github.com/Ivan-VHS/Reaper/pull/513) | [#393](https://github.com/Ivan-VHS/Pytyliki/pull/393) | [#242](https://github.com/Ivan-VHS/VentuSample/pull/242) | [#279](https://github.com/Ivan-VHS/OPlague/pull/279) | One shared hierarchy contract family; distinguishes logical IDs from runtime pointers and owner/generation/bounds-bound native handles; MMIO/DMA addresses are never persistent references |
| Project quality and identity | [#518](https://github.com/Ivan-VHS/Reaper/pull/518) | [#397](https://github.com/Ivan-VHS/Pytyliki/pull/397) | [#247](https://github.com/Ivan-VHS/VentuSample/pull/247) | [#284](https://github.com/Ivan-VHS/OPlague/pull/284) | Specialization, tactfulness, formula rigor, naming, marketing claims and evidence-backed recognition remain separate typed dimensions |
| Semantic and creative identity lexicons | [#515](https://github.com/Ivan-VHS/Reaper/pull/515) · [#514](https://github.com/Ivan-VHS/Reaper/pull/514) | [#394](https://github.com/Ivan-VHS/Pytyliki/pull/394) | [#243](https://github.com/Ivan-VHS/VentuSample/pull/243) · [#245](https://github.com/Ivan-VHS/VentuSample/pull/245) | [#280](https://github.com/Ivan-VHS/OPlague/pull/280) | Lexical/editorial catalogues are data, not executable language tokens or proof of strict dictionary synonymy |
| Backend federation | [#516](https://github.com/Ivan-VHS/Reaper/pull/516) | [#395](https://github.com/Ivan-VHS/Pytyliki/pull/395) | [#244](https://github.com/Ivan-VHS/VentuSample/pull/244) | [#281](https://github.com/Ivan-VHS/OPlague/pull/281) | Reaper owns common contracts and routing; each repo keeps its native backend and local authority |
| Structural consolidation | [#507](https://github.com/Ivan-VHS/Reaper/pull/507) | [#390](https://github.com/Ivan-VHS/Pytyliki/pull/390) | [#241](https://github.com/Ivan-VHS/VentuSample/pull/241) | [#278](https://github.com/Ivan-VHS/OPlague/pull/278) | Consolidate registries and ownership without collapsing domain boundaries or removing provenance |

## 2. Language, compiler and native ABI work

| Area | Relevant review units | Current boundary |
|---|---|---|
| Reaper plan IR, conformance and engine mechanisms | [Plan IR #500](https://github.com/Ivan-VHS/Reaper/pull/500), [PCE registry #497](https://github.com/Ivan-VHS/Reaper/pull/497), [Engine Foundry #498](https://github.com/Ivan-VHS/Reaper/pull/498) | Contracts and bounded subsystems do not by themselves establish a unified end-to-end compiler pipeline |
| Reaper source spans and domain-language work | [UTF-8 byte spans #470](https://github.com/Ivan-VHS/Reaper/pull/470), [Genreflow #481](https://github.com/Ivan-VHS/Reaper/pull/481), [genre semantics #480](https://github.com/Ivan-VHS/Reaper/pull/480) | Stream syntax proposals remain separate from Semantic Core v1 unless grammar and conformance explicitly adopt them |
| Pytyliki code generation and ABI | [Native Code Apparatus #382](https://github.com/Ivan-VHS/Pytyliki/pull/382), [ABI layout/ELF64 #384](https://github.com/Ivan-VHS/Pytyliki/pull/384), [semantic hardware IR #306](https://github.com/Ivan-VHS/Pytyliki/pull/306) | C11 native APIs and ABI evidence; no claim of a general Reaper compiler or unrestricted physical hardware backend |
| Ventu audio-domain language | [Ventu Audio Script #235](https://github.com/Ivan-VHS/VentuSample/pull/235), [MIDI validation #227](https://github.com/Ivan-VHS/VentuSample/pull/227) | Offline audio generation and validation remain distinct from live callback execution |
| OPlague device evidence | [Evidence adapter #269](https://github.com/Ivan-VHS/OPlague/pull/269), [fingerprints #264](https://github.com/Ivan-VHS/OPlague/pull/264), [Authenticode binding #261](https://github.com/Ivan-VHS/OPlague/pull/261), [managed lifecycle PR #407](https://github.com/Ivan-VHS/OPlague/pull/407) | Evidence does not itself authorize mutation; approved Windows changes run through the separate managed transaction executor |

## 3. Audio, mathematics and measurements

| Area | Relevant review units | Current boundary |
|---|---|---|
| Pytyliki audio analysis | [Genre envelope #365](https://github.com/Ivan-VHS/Pytyliki/pull/365), [EBU R128 #362](https://github.com/Ivan-VHS/Pytyliki/pull/362), [read-only evidence #352](https://github.com/Ivan-VHS/Pytyliki/pull/352) | Analysis and measurement; not an audio host |
| Ventu audio measurement and deterministic generation | [BS.1770 #219](https://github.com/Ivan-VHS/VentuSample/pull/219), [attack RMS #223](https://github.com/Ivan-VHS/VentuSample/pull/223), [deterministic streams #225](https://github.com/Ivan-VHS/VentuSample/pull/225), [DSP ownership #224](https://github.com/Ivan-VHS/VentuSample/pull/224) | Offline/rendering path; measured values retain sample-rate, window, unit and uncertainty provenance |
| Mathematical formalization | [Reaper #501](https://github.com/Ivan-VHS/Reaper/pull/501), [Pytyliki #385](https://github.com/Ivan-VHS/Pytyliki/pull/385), [VentuSample #237](https://github.com/Ivan-VHS/VentuSample/pull/237), [OPlague #274](https://github.com/Ivan-VHS/OPlague/pull/274) | A formalization catalogue is not a proof engine; distinguish specification, test evidence and mathematical proof |
| Repository and content artifacts | [Ventu artifact adapter #230](https://github.com/Ivan-VHS/VentuSample/pull/230), [OPlague snapshot API alignment #273](https://github.com/Ivan-VHS/OPlague/pull/273) | Versioned metadata and read-only evidence; no hidden execution of imported content |

## 4. Status and safety invariants

### PulseDSL
- Reaper: profile, plan schema and tests; parser and end-to-end executor are not implemented.
- Pytyliki: C11 bounded descriptor validator only; no plan executor, scheduler or physical MMIO/DMA/IRQ/firmware backend.
- VentuSample: fixed SPSC queue and typed xrun telemetry only; no live audio-device callback engine, graph scheduler or hard-real-time guarantee.
- OPlague: policy admission for read-only inspection only; no device writer or driver-management capability.

### Existing shared work
- The hierarchy PRs describe typed path/identifier/reference contracts; their manifests declare limited coverage and must not be represented as complete per-symbol inventories without generated evidence.
- Quality-profile PRs hold the six policy dimensions independently. Numerical comparisons need explicit units, precision, rounding and error bounds; recognition/marketing claims require evidence.
- Creative lexicons preserve source phrases and ordering but do not turn words into Reaper grammar or validate every phrase as a strict synonym.
- Backend-federation PRs are separate integration steps; a common adapter registry is not proof that every native backend is implemented.
- Structural-consolidation PRs coordinate ownership and indexes. Do not squash unrelated domain implementations into one change.

## 5. Recommended review sequence

1. Review the four hierarchy PRs together because they establish common identity and reference vocabulary.
2. Review the four quality-profile PRs and lexicon catalogues against that vocabulary.
3. Review backend-federation contracts and their native adapters.
4. Review PulseDSL plan schema, Pytyliki validation, Ventu transport and OPlague read-only policy as one cross-repository contract set.
5. Run cross-repository conformance only after the individual native builds and tests pass; merge each repository's PR independently, sequentially and with required approvals.

This matrix is a snapshot of work visible on 2 December 2026. PR state can change; merge state and CI are authoritative in GitHub.
