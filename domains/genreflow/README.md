# GENREFLOW domain for Reaper

GENREFLOW is the genre-oriented musical language/toolchain. Reaper owns the GENREFLOW language fixture and its Reaper-native executable
contract; VentuSample owns offline MIDI import and audio/DSP processing. The current
`.gen` compiler is retained under `bootstrap-c17/` as a bounded migration and
bootstrap source bundle; it is not a second language runtime embedded in
Reaper and is not yet the normative semantic authority.

## Current boundary

- `contract.rpr` is the Reaper-native, executable admission contract for genre
  and composition records (`genreflow.genre.v1` and
  `genreflow.composition.v1`).
- `conformance.rpr` is the positive/negative contract fixture used by Reaper's
  reference runtime and VM.
- `bootstrap-c17/source.tar.gz` contains the C17 lexer/parser/semantic checks,
  deterministic event generator, diagnostic MIR writer and Standard MIDI File
  format-1 encoder for `.gen` source. See `bootstrap-c17/README.md` before
  extracting it.
- VentuSample owns offline MIDI import and audio/DSP processing. GENREFLOW does
  not copy its MIDI parser or DSP kernels.
- Pytyliki owns bounded hardware/system discovery and generic metrics; it is
  not an audio-analysis or music-composition dependency.
- DAK consumes a separate Reaper `.rpr` admission contract for imported MIDI.

The v0.1 bootstrap emits MIDI and a diagnostic MIR text dump. It does not
implement serialized HIR/MIR ABIs, DSP LIR, synthesis, sample rendering,
WAV/FLAC output, realtime playback, plugin hosting, genre blending or
inheritance. Those are roadmap items, not current capabilities.

## VentuSample style atlas boundary

VentuSample owns the versioned [Universal Music Style Atlas](https://github.com/Ivan-VHS/VentuSample/blob/main/docs/MUSIC_STYLE_ATLAS_V1.md). Reaper validates the normalized `genreflow.style-atlas-entry.v1` interchange record and deliberately does not maintain a duplicate catalogue or claim that catalog-only labels have native rendering support.

## Example program

`examples/harlem_after_dark.gen` is the canonical source example used by the VentuSample MIDI interoperability fixture. It fixes the seed and declares the East Coast genre envelope, four sections, meter, tempo and harmonic center.

Build the bootstrap compiler from the source distribution and compile the example:

```sh
genref check examples/harlem_after_dark.gen
genref compile examples/harlem_after_dark.gen --emit midi --out harlem-after-dark.mid
```

## Verification

From the repository root:

```sh
python -m reaper --check domains/genreflow/conformance.rpr
python -m reaper domains/genreflow/conformance.rpr
python -m reaper --engine vm domains/genreflow/conformance.rpr
tar -xzf domains/genreflow/bootstrap-c17/source.tar.gz -C /tmp
cmake -S /tmp/genref-bootstrap -B build-genreflow -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build-genreflow --parallel 2
ctest --test-dir build-genreflow --output-on-failure
```

Read [the v1 domain and repository integration contract](../../docs/GENREFLOW_DOMAIN_V1.md)
for the ownership map and versioned record layouts.
