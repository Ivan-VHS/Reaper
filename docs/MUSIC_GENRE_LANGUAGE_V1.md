# Reaper Music Genre Language — v1

**Status:** Implemented native genre-descriptor parser and semantic profile operations; not yet integrated into the general-purpose expression AST, Python reference runtime, MIDI event compiler or audio renderer.

## Model

A genre is a versioned semantic contract, not a string tag. The v1 descriptor contains:

- tempo and meter bounds;
- swing, density and energy intervals;
- aggression, brightness and sample-affinity coordinates;
- required and optional musical-role bitsets;
- a stable 64-bit generation seed.

The native API lives in `include/reaper/music_genre.h` and `src/music_genre.c`. The interoperable JSON profile is defined by [`music-genre-profile.v1.schema.json`](../schemas/music-genre-profile.v1.schema.json); VentuSample's report pins this schema by immutable Reaper commit. It uses the existing bounded UTF-8 Reaper lexer, consumes one complete declaration and validates all fields before publishing the output structure.

## Source grammar

```text
genre neo_dipset {
    bpm_min: 86
    bpm_max: 104
    meter_numerator: 4
    meter_denominator: 4
    swing_min: 0.56
    swing_max: 0.63
    density_min: 0.45
    density_max: 0.78
    energy_min: 0.65
    energy_max: 0.92
    aggression: 0.72
    brightness: 0.38
    sample_affinity: 0.94
    required_roles: 27
    optional_roles: 100
    seed: 40918
}
```

All 16 fields are required exactly once. Numeric domains are finite and bounded. Unknown fields, duplicate fields, trailing declarations and malformed values are rejected with source line and column.

The parser is a dedicated descriptor frontend; the general Reaper expression parser still parses expressions only. The declaration is not currently accepted by `reaper-c` as a complete program.

## Semantic operations

- `reaper_music_genre_validate_v1` checks ranges, meter, identifiers and role-mask consistency.
- `reaper_music_genre_accepts_v1` checks a concrete tempo/groove/energy point and required roles against a contract.
- `reaper_music_genre_blend_v1` deterministically interpolates two compatible profiles. v1 requires equal time signatures; weights must be finite, non-negative and not both zero. Required roles are unioned.
- `reaper_music_genre_distance_v1` returns a normalized Euclidean distance over tempo, swing, density, energy and texture coordinates.

The distance is a geometric descriptor metric, not a claim of cultural similarity or an automatic genre-recognition model.

## Determinism and boundaries

No random source is consulted. A profile's seed is data for downstream deterministic composition. The native API allocates no memory after the lexer returns its token array, performs no audio I/O, loads no plugins and does not promise real-time rendering.

## Verification

The native CTest target `native-music-genre` covers parsing, required fields, duplicate rejection, contract acceptance, deterministic blending and invalid constraints.

## Remaining integration

The next stages are typed genre nodes in canonical HIR/MIR, reference/native conformance, deterministic event generation, MIDI export, a bounded DSP graph and explicit render backends. Until those exist, this implementation is a real native semantic slice, not a complete musical compiler.
