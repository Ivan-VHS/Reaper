# Semantic domain ecosystem architecture v1

**Status:** implementation proposal with reviewable source changes in Reaper, DAK and VentuSample; not a claim that all peer integrations have merged or passed CI.

## 1. Canonical ownership

The linked GitHub account currently exposes eight Ivan-VHS repositories, but this domain-specific design involves six participants rather than treating every repository as an interchangeable execution target. Each project owns a different layer. Shared terminology is canonical in Reaper; temporal message policy belongs to the DAK repository (Duck OS); audio-facing projection belongs to VentuSample. Ynifed and MEMENTO are in the wider inventory but are outside this design and retain their independent contracts.

| Repository | Owned responsibility in this design | Change in this delivery |
|---|---|---|
| Reaper | Canonical terminology, exact ordered vocabularies, Reaper-native validation and source provenance | Source module, full-order fixture, CI gate and language specification in PR #515 |
| DAK repository / Duck OS | Chronological message-window policy, cursor semantics, ordered merge and dual-engine contract tests | ChronoScroll source module and root integration tests in PR #291 |
| VentuSample | Audio-facing display vocabulary for the two anthem families; numeric genre and rendering contracts remain separate | Versioned JSON projection and schema in PR #245 |
| Pytyliki | Native bounded memory, numeric and device mechanisms only when a concrete native adapter is required | No new stream runtime or ABI claimed; existing stream-native primitives remain a separately specified target |
| OPlague | Device/plugin trust, capability checks, quarantine and isolation boundaries | Existing policies remain authoritative; a descriptive label never grants a capability |
| Kaskad | Mathematical research records, exact computation evidence and provenance | No business/persona taxonomy is copied into the mathematical corpus |

A repository is not modified merely to make the change count six. This avoids placing music terminology in a processor library, personal-brand labels in a security broker, or descriptive phrases inside a mathematical theory.

## 2. Semantic terminology

The canonical Reaper module is `domains/semantic_lexicons.rpr`. It exports five named profiles through the existing `.rpr` grammar:

| Profile | Canonical concept | Exact entries |
|---|---|---:|
| `mogul_scale` | Mogul | 20 |
| `opulence_tier` | Luxury Mogul | 20 |
| `persona_forge` | Luxury Mogul Identity | 20 |
| `dipset_ascent` | God-level Modern Dipset Anthem | 20 |
| `metro_grit_luxe` | Luxe Raw NYC Anthem | 20 |

Every profile is ordered metadata. Reaper's `column_valid` rejects non-lists, any count other than 20, empty/non-text entries and exact duplicates. The conformance fixture compares each full list against the expected 20-item array; a change in spelling or order fails. This is a curated display vocabulary, not a dictionary claim that all phrases are strict synonyms.

The lists do not identify, classify or assert wealth, status, character, location or culture about any real person. Natural-language inference and fuzzy matching are outside the contract.

## 3. ChronoScroll message history

The ChronoScroll policy is owned by DAK in `dak/storage/chrono_scroll.rpr`. It is separate from `dak/storage/history.rpr`, which models branchable revision history.

A message record is `[message_id, created_at_ms, body_text]`. The stable keyset cursor is `[created_at_ms, message_id]`. Storage queries use descending tuple order; a bounded fetched page is reversed before it enters the strictly ascending UI buffer. The message ID tie-break makes equal timestamps deterministic.

The current Reaper policy module specifies and validates page boundaries, single-flight earlier fetch, 40-message page cap, 10-message prefetch threshold, 200-message context cap, duplicate handling, conflicting IDs, gap disposition, retry schedule and loading-state text. A database adapter, network fetcher, persistent chat store and native chat UI are separate implementation gates; none is implied by the policy contract.

DAK's existing `.github/workflows/reaper-contracts.yml` checks every DAK `.rpr` source file and runs `contract_tests.rpr` through both Tree-walk and VM engines.

## 4. Audio-facing projection

VentuSample receives only the `dipset_ascent` and `metro_grit_luxe` profiles as `vocabulary/anthem_identity.v1.json`. The projection pins the canonical Reaper source revision and has a JSON Schema requiring two profiles with 20 unique, non-empty labels each.

This metadata does not configure BPM, swing, density, aggression, sample selection, DSP modules, plugins, MIDI or render output. Existing Reaper `reaper.music.genre-profile.v1`, VentuSample's built-in genre contracts, preset v1, pack v2 and genre-report v1 remain independent and unchanged.

## 5. Peer boundaries and dependency graph

```text
Reaper semantic lexicons
        |
        v
VentuSample audio-label projection
        |
        v
Existing numeric genre contracts / offline render

DAK ChronoScroll message policy
        |
        v
Storage adapter / native UI (separate implementation gates)

Pytyliki: optional bounded native primitives only when required
OPlague: trust/capability enforcement remains independent
Kaskad: provenance/evidence records; no creative taxonomy imports
```

There is no runtime dependency from DAK to VentuSample or vice versa. Consumers preserve the exact terms and source revision rather than silently normalizing or translating them.

The merge dependency is: **Reaper canonical source → VentuSample projection**. DAK's chronological policy is independent. Reaper and DAK PRs can be reviewed in parallel; the VentuSample projection should be finalized against the canonical Reaper source revision.

## 6. Acceptance and status reporting

| Gate | Evidence required | Current status |
|---|---|---|
| Reaper vocabulary | Exact 5 × 20 arrays; negative validation cases; Tree-walk CI marker | PR #515 open; CI queued |
| DAK history policy | Keyset boundary, order, deduplication, conflict, retry and context tests in both engines | PR #291 open; CI queued |
| VentuSample projection | Versioned source-pinned JSON and exact 20-item schema | PR #245 open; CI queued |
| Native message storage / transport / UI | Concrete implementation, adapter tests, resource and recovery evidence | Not delivered by this change |
| Native stream runtime in Pytyliki | Public versioned ABI, caller-owned buffer rules and independent conformance evidence | Not delivered; existing target specification remains separate |
| Security isolation in OPlague | Host-enforced boundaries and security evidence, not just descriptor validation | Existing policy scope unchanged |
| Mathematical claims in Kaskad | Formal proof or explicitly classified computational evidence | No claim introduced |

A created file or passing lexical contract is not evidence of an implemented runtime adapter. PR checks must complete on their exact head commits before claiming successful verification. Protected main branches remain unchanged; all changes are isolated in reviewable draft pull requests.
