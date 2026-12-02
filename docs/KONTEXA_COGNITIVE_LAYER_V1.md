# Kontexa Cognitive Layer v1

## Purpose

Kontexa adds a cognitive analysis and editorial-decision layer without pretending that lexical statistics prove symbolism or that vowel-group heuristics constitute phonetic scansion.

## Contracts

- **Counterpoint chronology:** repeated two- and three-word lexical motifs are tracked across document sections. Each event has a source position, excerpt and section identity. The trajectory labels (reappearing, recurring, intensifying, fading) describe distribution only; symbolic interpretation remains an editorial decision.
- **Score layer:** counts lines, words, punctuation pauses, rough vowel-group syllable estimates, sentence-length variation, abstract-suffix ratio and initial-letter clusters. The output declares its approximation and does not claim stress, phonemes or meter.
- **Tension map:** quotes, contrast markers, figurative cues and common polysemous words are surfaced as candidate translation gaps. They are not silently normalized.
- **Counterfactual branches:** a configured provider proposes exactly four strategies: literal, idiomatic, subtext and terminological. Every branch must include meaning gain, meaning loss and adjacent-text effect. Invalid or incomplete branch JSON is rejected.
- **Resonance contract:** only user-approved editorial decisions enter the translation context. Supported scopes are voice, motif, rhythm, compensation, gap and register. Each decision is bounded and validated.
- **Sync anchor:** a SHA-256 fingerprint over document outline and full source text binds the analysis to an exact document revision. Editorial decisions also participate in translation-cache identity.

## Interaction and safety

Counterfactual output is review-only. It never changes the target document by itself. Applying a branch requires selecting a target range and confirming replacement. Approved editorial decisions are stored locally in the browser profile, can be revoked, and support restoring the previous contract snapshot.

Model-produced branches are hypotheses. The UI labels their trade-offs and requires the editor to choose. Source text and context remain untrusted data in provider prompts.

## API

- `POST /api/cognition` — deterministic profile (`kontexa.cognition.v1`).
- `POST /api/branches` — four validated translation branches from the configured provider.
- `POST /api/jobs` accepts `editorial_decisions`, which are validated and included in each segment's context passport.

## Vocabulary mapping

| Product term | Implemented mechanism |
|---|---|
| Смысловой камертон | Approved motif/voice anchors |
| Тональная память | Persistent approved voice/register decisions |
| Контрапунктная хронология смысла | Cross-section lexical recurrence timeline |
| Слой-партитура | Approximate acoustic/rhythm profile |
| Компенсаторный сдвиг | Explicitly saved compensation decision |
| Вектор-след | Directed motif-return edges between sections |
| Синхро-якорь | Content-derived document fingerprint |
| Резонанс-контракт | Validated editorial decision set |
| Когнитивный зазор | Explicit preview and apply confirmation |
| Антихрупкий откат | Local decision history and restore action |
| Пульс-слой | Compact document/motif/tension metrics |

Light relief, semantic accent and contextual node are implemented as the soft visual hierarchy and grouped cognitive workspace in the local UI.
