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

## Runtime implementation

The v1 JSON dataset now has a bounded native reader and semantic verifier:

- include/reaper/akira_world.h — public C17 API and borrowed character/event views.
- src/akira_world.c — strict JSON load, stable-ID indexing, enum and reference checks, date validation, strictly ordered events and causal-cycle detection.
- tools/akira_world_check.c — reaper-akira-check PATH.json command-line validator.
- tests/test_akira_world.c — native positive, negative, malformed-input and lookup coverage.
- domains/akira/contract.rpr and domains/akira/conformance.rpr — Reaper-native policy functions for schema identity, reference membership and timeline ordering.

The reader reuses the existing HARW strict JSON parser. It does not introduce a second JSON parser. The public load API owns its parsed document; string fields returned by lookup calls are borrowed and remain valid until reaper_akira_world_free().

Run the native checker after building Reaper:

~~~sh
reaper-akira-check domains/akira/world.v1.json
~~~

The native checks cover stable IDs per collection, typed record fields, known relationship endpoints, valid calendar dates, known references, earlier causal predecessors and an acyclic event graph. The Reaper policy fixture is included in verify-all for both the tree-walk runtime and VM.

## Compiler boundary

This is a domain-level Story IR, not a replacement for reaper.ir.v1 or Canonical Typed IR v1. The loader produces a verified domain object; it does not emit compiler IR, opcodes or machine code. No source-language JSON literal syntax, general JSON module loader, native AOT lowering or world simulator is implied.

A future Story IR-to-Typed-IR adapter must preserve continuity scope, provenance, stable identity, chronological precision and cross-reference integrity, and must map strings/aggregates only through a separately verified representation. The current compiler's text/aggregate/native support is not sufficient to claim direct compilation of this entire document.

The module is a queryable narrative data runtime, not a game engine or a canonical explanation of every ambiguity in the work.
