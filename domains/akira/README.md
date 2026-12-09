# Akira World IR v1

This folder contains a continuity-aware narrative world model for the Akira manga and animated film.

## Files

- world.v1.json — canonical domain data: timelines, characters, factions, places, psychic phenomena, relationships, themes and adaptation notes.
- ../../schemas/reaper.akira-world-ir.v1.schema.json — machine-readable structural contract.
- ../../docs/AKIRA_WORLD_IR_V1_RU.md — Russian-language design and semantics.

## Model boundaries

- Manga and film continuity are represented separately; shared facts are explicitly marked shared.
- Every event has an ordered position and a precision-aware time value. Unknown dates remain relative instead of being guessed.
- Character, faction, location and phenomenon references use stable IDs.
- Causal event links are data, not a claim that the compiler has proved a causal theory.
- Psychic abilities are modeled as fictional narrative phenomena, not as real-world scientific or medical claims.
- Interpretive themes remain separate from in-world events.
- The source record identifies the user-provided outline as the dataset's input provenance.

## Compiler boundary

This is a domain-level Story IR, not a replacement for reaper.ir.v1 or Canonical Typed IR v1. It does not add source syntax, opcode definitions, native lowering, VM execution or a JSON loader. The current compiler's text/aggregate/native support is not sufficient to claim direct compilation of this entire document.

A future importer must preserve continuity scope, provenance, source maps, stable identity, chronological precision and cross-reference integrity before mapping this model into typed compiler IR.

The current model is static data and a versioned contract. It must not be presented as an executable game engine, world simulator or canonical explanation of every ambiguity in the work.
