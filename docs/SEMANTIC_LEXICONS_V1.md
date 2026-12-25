# Semantic domain lexicons v1

**Status:** Reaper-native, metadata-only source module with executable Tree-walk / VM conformance example.

## Ownership

The canonical source is `domains/semantic_lexicons.rpr`. It uses the existing Reaper `.rpr` grammar and runtime. The domain labels below are named profiles inside Reaper; they are not six new standalone language implementations or independent parsers.

| Internal profile name | Canonical concept | Exact cardinality |
|---|---|---:|
| `MogulScale` | Mogul | 20 |
| `OpulenceTier` | Luxury Mogul | 20 |
| `PersonaForge` | Luxury Mogul Identity | 20 |
| `DipsetAscent` | God-level Modern Dipset Anthem | 20 |
| `MetroGritLuxe` | Luxe Raw NYC Anthem | 20 |

The exported functions preserve the supplied order, capitalization, spaces and hyphenation. Array position is the canonical ordinal: element zero is displayed as item 1 and element nineteen as item 20.

## Validation contract

`column_valid` accepts a column only when:

- the input is a Reaper list;
- the list contains exactly 20 entries;
- every entry is non-empty text;
- no label is duplicated (exact, case-sensitive comparison).

`catalog_valid` applies the same contract to all five columns. The conformance example also checks order anchors and rejects 19-entry, duplicate, blank and non-list inputs.

Run the fixture from the repository root:

```sh
python -m reaper --check examples/semantic_lexicons.rpr
python -m reaper examples/semantic_lexicons.rpr
python -m reaper --engine vm examples/semantic_lexicons.rpr
```

The expected terminal marker is `REAPER_SEMANTIC_LEXICONS_V1:PASS`.

## Semantic boundary

These are curated display and discovery labels. The catalog does not assert that every phrase is a strict dictionary synonym, does not infer wealth or personal attributes, and does not rank real people. Music labels are descriptive metadata only: they do not themselves configure tempo, swing, sample selection, plugin loading, MIDI, DSP, or rendering. Numeric musical behavior remains in the versioned Reaper music-genre contract and VentuSample's offline renderer.

## Cross-repository consumers

- **VentuSample** may vendor a versioned audio-only projection of the two anthem columns; Reaper remains the canonical term owner.
- **DAK** consumes only validated audio profile metadata through GENREFLOW admission. It does not interpret artist/persona labels as device or privilege policy.
- **Pytyliki** remains the owner of bounded native numeric and buffer mechanisms; no second lexicon parser or NLP engine is introduced.
- **OPlague** treats plugin/device metadata as untrusted input and never grants capabilities because a label contains words such as "elite", "royal" or "mogul".
- **Kaskad** does not convert these descriptive phrases into mathematical claims or evidence.

Cross-repository consumers must pin the Reaper source revision and preserve exact strings. They must not silently reorder, normalize, translate or fuzzy-match labels.
