# Linguistic System v1

**Owner:** Reaper  
**Consumer:** Pytyliki  
**Status:** implemented native C17 read-only concept catalogue; .rpr semantic/runtime binding is not yet implemented.

## Purpose

Linguistic System v1 gives Reaper a stable vocabulary for describing human languages, language varieties, communication modalities, expressions, lexical resources and symbolic communication systems. It is a semantic taxonomy, not a flat thesaurus: several supplied words overlap in everyday use but have different technical meanings.

The canonical machine-readable contract is `language/linguistic_system.v1.json`, validated against `language/linguistic_system.v1.schema.json`. Pytyliki mirrors the same versioned data and provides a C11 consumer API.

## Concept model

| Layer | Concepts | Boundary |
|---|---|---|
| Language system | linguistic system, human language, natural language, artificial language, constructed language, formal language | A language is the rule-governed sign system, not merely an utterance or channel |
| Linguistic study | linguistics | The discipline that studies language; it is not itself a language |
| Modality / medium | spoken, written, signed language; communication medium | A modality carries language; it does not define the whole language |
| Symbolic communication | symbolic system, communication code, communication protocol | A code maps signs to meanings; a protocol governs exchange and sequencing |
| Form and variety | speech form, dialect, vernacular, patois, idiom-variety | Varieties are systematic forms of language; labels do not rank linguistic complexity |
| Expression and discourse | expression system, expression, locution, idiom-expression, discourse, diction | Utterances and connected language use are not interchangeable with a lexicon |
| Lexical resources | lexicon, vocabulary, terminology, jargon, argot | A lexicon is an inventory; vocabulary is the set known/used; terminology is domain-specific |
| Language identity | native language, foreign language | Relative to a speaker and acquisition context, not a property of a language tag alone |

## Important distinctions

- **Natural language** develops through community use; **constructed language** is deliberately designed. Both are languages.
- **Formal language** means a set defined by explicit formation rules. It does not mean only polite or official speech.
- **Spoken**, **written** and **signed** are modalities. A human language may use more than one modality or have a distinct signed form.
- **Dialect**, **vernacular** and **patois** are related variety labels, not exact universal synonyms. A dialect is not an inferior form of language.
- **Idiom** is polysemous in this catalogue: lookup returns both a variety sense and a fixed-expression sense. Callers must handle multiple matches.
- **Jargon** is specialist vocabulary; **argot** is group-specific vocabulary that may be intentionally opaque.
- **Discourse** is connected language use; **lexicon** is a lexical inventory. They are not synonyms.
- **Communication code** and **communication protocol** are related but distinct: mapping signs is not the same as governing message exchange.

## Native API

`include/reaper/linguistic_system.h` exposes a deterministic, allocation-free, read-only C17 catalogue:

- `reaper_linguistic_system_count()` and `reaper_linguistic_system_at()` enumerate concepts;
- `reaper_linguistic_system_find_id()` resolves a stable concept identifier;
- `reaper_linguistic_system_lookup()` searches canonical labels and aliases;
- `reaper_linguistic_system_validate()` checks ids, aliases, parent references and hierarchy cycles.

Lookup compares ASCII letters without case sensitivity. Non-ASCII UTF-8 bytes are compared exactly. It returns the total match count even when the output buffer is smaller; no heap allocation or locale-dependent case folding is performed.

## Reaper integration boundary

The C17 catalogue is implemented and tested. It does **not** yet add .rpr keywords, AST node kinds, parser productions, standard-library callables, Unicode normalization, translation, ASR/TTS, machine translation or general NLP. No runtime or native-AOT parity is claimed for those capabilities. The stable IDs and definitions are the contract from which later Reaper semantic/IR integration can be specified.

The catalogue has no file, network, clock, device or process effects. It is safe to enumerate without enabling host capabilities.
