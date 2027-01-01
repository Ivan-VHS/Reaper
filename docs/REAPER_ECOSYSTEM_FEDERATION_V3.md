# Reaper ecosystem repository federation v3

**Scope:** nine connected peer repositories.  
**Coverage:** 86 versioned Reaper contract systems per peer; 774 total.  
**Source language:** Reaper `.rpr`.  
**Current execution proof target:** Reaper parser, static checker and Python reference runtime.  
**Native C17:** explicitly not claimed for this module set.

## Architecture

The v3 federation supersedes the 45-system v2 integration while retaining both the v2 JSON registry and its static Reaper entry point as an immutable historical snapshot. The v3 smoke fixture executes the v2 compatibility functions and ensures that its 45-system count and four-field row shape remain stable. Every new system has a unique ID, a versioned handoff schema, a named Reaper craft function and positive/negative fixtures. The 81 added entries in each module are contract-boundary validators: they validate versioned records and provenance before a peer-owned runtime accepts an operation. They do not duplicate specialist engines.

| Peer | Repository | Reaper module | Systems |
|---|---|---|---:|
| pytyliki | `Ivan-VHS/Pytyliki` | `ecosystem/pytyliki.rpr` | 86 |
| oplague | `Ivan-VHS/OPlague` | `ecosystem/oplague.rpr` | 86 |
| ventusample | `Ivan-VHS/VentuSample` | `ecosystem/ventusample.rpr` | 86 |
| duck | `Ivan-VHS/DAK` | `ecosystem/duck.rpr` | 86 |
| kaskad | `Ivan-VHS/Kaskad` | `ecosystem/kaskad.rpr` | 86 |
| ynifed | `Ivan-VHS/Ynifed` | `ecosystem/ynifed.rpr` | 86 |
| memento | `Ivan-VHS/MEMENTO` | `ecosystem/memento.rpr` | 86 |
| sam | `Ivan-VHS/SAM` | `ecosystem/sam.rpr` | 86 |
| kungen | `Ivan-VHS/Kungen` | `ecosystem/kungen.rpr` | 86 |
| **Total** | **9 repositories** | | **774** |

## Five original domain operations plus 81 typed handoff contracts

Each adapter retains its original five domain-focused systems and adds 81 uniquely named contract-entry points. The complete machine index is `ecosystem/repository_federation.v3.json`; each `system_details` entry records its stable ID, contract, craft function and implementation class. The Reaper source catalogue contains the same six fields and is validated against the JSON registry in Python tests.

The additional 81 contracts in each module are separated by the peer's problem domain:
- **Pytyliki:** CPU/ISA, topology, memory, benchmarks, embedded target metadata, native ABI and measurement evidence.
- **OPlague:** PnP facts, normalized IDs, INF/UDRV package metadata, signature evidence, bounded inspection and evidence cases.
- **VentuSample:** deterministic sessions, tempo/meter maps, PCM/WAV sources, chopping, effects, rhythm, phrases, loudness analysis and export metadata.
- **Duck / DAK:** boot stages, memory, DABI64, ELF/VFS, processes, scheduler, drivers, package/update lifecycle and Mora desktop metadata.
- **Kaskad:** finite K3 representation, arithmetic, exact rational values, sequences, claims, proof obligations, counterexamples, experiments and publications.
- **Ynifed:** decision archive, YNI graphs, YNQ schemas, NQL plans, proof modules, revisions, relationships, integration contracts and evidence.
- **MEMENTO:** stickers, tasks, memos, alerts, lifecycle, graph links, workspace, Capsule snapshot and outbox contracts.
- **SAM:** repository allow-lists, branch rules, PR/review state, check-runs, dependency impact, merge queue, workflows and automation receipts.
- **KUNGEN:** kihon, kata, bunkai, kumite metadata, technique catalogues, practice records, safeguarding, sources, glossary and historical evidence.

The newly added craft functions share a single bounded record-envelope validator inside each module, but each function is independently named and bound to its own schema and error code. This is a versioned admission/validation layer, not an assertion that each domain engine or external side effect has been reimplemented in Reaper.

## Reaper source and compiler verification

The CI gate performs three distinct checks:

1. **Parser and static checker:** `python -m reaper --check` on all nine peer modules, the federation entry point and the complete smoke program.
2. **Reference runtime:** the smoke program imports all nine modules and invokes every contract entry point with one valid record and one deliberately wrong schema. The nine original domain functions also retain their positive/negative domain fixtures.
3. **Python manifest audit:** verifies 9 × 86 = 774 unique IDs, 774 unique exported craft functions, exact manifest/source agreement and two direct smoke invocations per function.

The v3 machine manifest records the proof boundary explicitly:
- parser/static checker: required CI evidence for every module;
- Python tree-walk reference runtime: positive/negative evidence for every function;
- bytecode VM: not claimed until an independent VM conformance run is added;
- native C17: unsupported for these function/call/list/module/import surfaces in the current compiler slice.

A green reference-runtime workflow does **not** mean that every function has native C17 code generation. That claim requires a separate Typed AST/IR lowering implementation and native conformance tests. Do not change the native status based on parsing or interpreter success.

## Ownership and effects

- Reaper owns language semantics, handoff schemas, deterministic plans and validation.
- Each peer repository owns its native domain engine and real execution.
- No network crawling, GitHub writes, automatic merges, driver changes, kernel/syscall execution, audio rendering, persistence, cryptographic verification or hidden wall-clock access is added.
- A plan returned by an adapter is not an executed operation. Host effects require a separately reviewed and explicitly granted adapter.
- Signature metadata is not signature verification; a digest is not authenticity; a proof status is admitted only with its source/config digest; KUNGEN safeguarding metadata does not constitute training.

## Commands

From the Reaper checkout:

```sh
python -m reaper --check ecosystem/pytyliki.rpr
python -m reaper --check ecosystem/oplague.rpr
python -m reaper --check ecosystem/ventusample.rpr
python -m reaper --check ecosystem/duck.rpr
python -m reaper --check ecosystem/kaskad.rpr
python -m reaper --check ecosystem/ynifed.rpr
python -m reaper --check ecosystem/memento.rpr
python -m reaper --check ecosystem/sam.rpr
python -m reaper --check ecosystem/kungen.rpr
python -m reaper --check backend/repository_federation.v2.rpr
python -m reaper --check backend/repository_federation.v3.rpr
python -m reaper --check examples/ecosystem_federation_smoke.rpr
python -m reaper examples/ecosystem_federation_smoke.rpr
python -m unittest tests.test_repository_federation -v
```

The v3 acceptance gate is the exact-head CI result. A local source declaration or a manifest row is not itself evidence of compiler or runtime support.
