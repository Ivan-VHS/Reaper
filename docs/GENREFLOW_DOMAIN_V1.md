# GENREFLOW domain and ecosystem integration v1

**Status:** integrated alpha domain contract  
**Language source:** `.gen` (GENREFLOW)  
**Canonical domain policy:** Reaper `.rpr`  
**Native bootstrap:** C17, explicitly non-authoritative  
**MIDI exchange:** Standard MIDI File format 1, PPQ 480

## 1. Ownership

| Repository | Owns | Must not own |
|---|---|---|
| Reaper | Genre semantics, composition contracts, source/IR policy, compiler orchestration and Studio integration boundary | DSP kernels copied from VentuSample; audio device drivers |
| VentuSample | Offline MIDI import, deterministic audio/sample processing, WAV pack and DSP implementation | Genre-language parser or canonical genre law definitions |
| Pytyliki | Bounded processor/system discovery, generic metrics and hardware evidence | Audio analysis, musical composition or duplicate VentuSample DSP modules |
| DAK | DAK audio/MIDI admission policy and future native device/runtime enforcement | A host DAW, hidden audio capture or implicit playback |
| OPlague | Plugin trust, provenance and sandbox policies | GENREFLOW semantics or audio renderer |
| Kaskad | Mathematical research and proof work | Runtime music generation |

The audio ownership boundary is now singular: VentuSample owns audio analysis,
DSP and generated-pack semantics. Pytyliki remains an independent hardware and
generic-metrics project; no audio-analysis module is imported from it. GENREFLOW consumes its public file-format
boundary rather than copying those sources back.

## 2. Reaper record layouts

`domains/genreflow/contract.rpr` defines these positional records for the
current v1 admission boundary. They are lists because the existing Reaper
reference semantics already provides bounded list values and explicit
`kind`/`size` checks.

### Genre: `genreflow.genre.v1`

`[schema, name, tempo_min, tempo_max, swing_min, swing_max, meter_num,
meter_den, density_min, density_max, energy_min, energy_max, roles]`

Tempo is BPM; swing, density and energy are normalized to 0..1. Meter
numerators are 1..32 and denominators are 1, 2, 4, 8 or 16. Current roles are
kick, snare, hat, bass, sample and lead. A v1 genre admits one to six role
entries.

### Style Atlas Entry: `genreflow.style-atlas-entry.v1`

The style atlas is a VentuSample-owned vocabulary. Reaper does not vendor or
maintain a parallel genre list. This contract validates one normalized row at
the boundary:

`[schema, id, family, genre, style, source, source_id, generation_support, native_profile_id]`

- `source` is `musicbrainz` or `ventusample-native`.
- `generation_support` is `catalog_only` or `native_profile`.
- A `catalog_only` row must use `none` for `native_profile_id`.
- A native VentuSample row must declare a concrete renderer profile ID.
- MusicBrainz identifiers remain source references; the taxonomy placement
  does not assert that one universal classification is culturally definitive.

The contract admits the record shape only. VentuSample owns catalogue updates,
source attribution, editorial classification, UI discovery and the actual
render-profile mapping. A catalogue row never implies that the renderer can
synthesize that style.

### Composition: `genreflow.composition.v1`

`[schema, title, tempo, swing, meter_num, meter_den, root_pitch_class,
mode, seed, sections]`

`root_pitch_class` is 0..11. Mode is `major` or `minor`. A composition contains
one to eight sections. Each section is `[name, bars, density, energy]`, with
1..256 bars and section density/energy inside the selected genre bounds.

The contract verifies input shapes, ranges, meter agreement, role names and
section constraints. It does not infer harmony, generate notes or render
samples. Those remain compiler/runtime responsibilities and are not implied
by successful policy admission.

## 3. Bootstrap and determinism

`bootstrap-c17/source.tar.gz` retains the standalone GENREFLOW 0.1 compiler
source as a migration/bootstrap artifact. It has its own lexer, parser,
semantic checks, seeded event generator, MIR diagnostic dump, MIDI format-1
writer and conformance shell test. Its direct lowering path is not
misrepresented as a serialized HIR → MIR → LIR pipeline. The Reaper `.rpr`
domain contract is the canonical policy boundary; the C17 bootstrap must
converge on it through versioned conformance fixtures before it can be
promoted.

The bootstrap uses a source-visible integer seed and fixed traversal order.
The seed plus compiler version is part of the reproducibility boundary. A
future stable release must version the PRNG and pattern algorithms to avoid
silent output drift across compiler upgrades.

## 4. Audio and file-format boundary

The current interoperable output is Standard MIDI File format 1 at 480 PPQ.
It carries note events, tempo and time signature metadata; it does not carry
samples, instrument presets, plugin state, a rendered mix or mastering.

VentuSample is the canonical offline importer/processor. Its existing bounded
MIDI parser accepts SMF format 0 and 1, reports tempo/time-signature and
note events, and does not schedule playback. A dedicated GENREFLOW golden
fixture and CI test protect this boundary.

Pytyliki may analyze a future rendered in-memory buffer using its existing
read-only `pytyliki_audio_analyze_v1` mechanism. That API is not a `.gen`
compiler, MIDI reader or audio renderer. It must not mutate, normalize, clip,
open devices or retain caller-owned sample memory.

DAK admits a parsed MIDI metadata record only for bounded offline import. The
policy rejects unsupported divisions, malformed timing metadata, unbounded
track/event counts, audio-callback execution and external upload. This is an
admission contract only; kernel playback and device scheduling are not
implemented by the policy fixture.

## 5. Release gates

Before GENREFLOW 1.0:

1. Publish a normative grammar, source spans and stable diagnostic codes.
2. Make HIR, MIR and LIR typed and serialized, with SourceMap and compatibility
   policy; do not treat the current MIR text report as a stable ABI.
3. Add genre inheritance/blending with deterministic conflict resolution.
4. Add harmonic validation and instrument-role/range constraints.
5. Define DSP graph ownership, sample formats, latency and memory budgets.
6. Implement bounded offline synthesis and WAV/FLAC export in the audio owner.
7. Add golden audio tests and cross-version deterministic replay.
8. Keep realtime callbacks, device drivers and network/distributed rendering
   behind separate explicit contracts and later maturity gates.
