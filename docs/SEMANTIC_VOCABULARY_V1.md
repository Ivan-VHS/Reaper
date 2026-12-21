# Semantic Vocabulary Engine v1

**Status:** Reaper-native metadata module with deterministic Tree-walk / VM conformance coverage.

## Ownership and scope

The canonical implementation is \`domains/semantic_vocabulary.rpr\`. It uses the existing Reaper grammar and is imported as an ordinary module. It adds no keywords, parser, runtime, host I/O, network access, persistence or natural-language inference.

Each profile has a canonical headword and exactly twenty ordered English alternatives:

| Profile ID | Headword | Domain | Entries |
|---|---|---|---:|
| \`best\` | Best | Quality and distinction | 20 |
| \`billionaire\` | Billionaire | Business wealth and scale | 20 |
| \`anthem\` | Anthem | Music and collective expression | 20 |
| \`material\` | Material | Materials and supplies | 20 |
| \`code\` | Code | Software and computation | 20 |
| \`span\` | SPAN | Extent and measurement | 20 |
| \`ui\` | UI | Interface and interaction design | 20 |
| \`builder\` | Builder | Creation and implementation | 20 |

The headword is metadata and is not counted among the twenty alternatives. The catalog contains eight groups and 160 alternatives.

## Public function API

| Function | Contract |
|---|---|
| \`quality_terms()\`, \`billionaire_terms()\`, \`anthem_terms()\`, \`material_terms()\`, \`code_terms()\`, \`span_terms()\`, \`ui_terms()\`, \`builder_terms()\` | Return one exact, ordered 20-item Reaper list. |
| \`vocabulary_catalog()\` | Return all group records as \`[id, headword, domain, relation, terms]\`. |
| \`vocabulary_group(group_id)\` | Return one group record, or \`nothing\` for an unknown ID. |
| \`vocabulary_terms(group_id)\` | Return the group's alternatives, or an empty list for an unknown ID. |
| \`vocabulary_term(group_id, ordinal)\` | Return a one-based item; invalid, fractional or out-of-range ordinals return \`nothing\`. |
| \`vocabulary_has_exact(group_id, label)\` | Perform case-sensitive exact membership. |
| \`vocabulary_find_exact(label)\` | Return every exact hit as \`[group_id, ordinal, label]\`; non-text queries return an empty list. |
| \`vocabulary_column_valid(terms)\` | Require a list of exactly twenty non-empty text entries with no exact duplicates. |
| \`vocabulary_catalog_valid()\` | Validate all eight group records, unique IDs and every 20-item column. |
| \`vocabulary_catalog_report()\` | Return \`[true, "ok", 8, 160]\` when the catalog is valid. |

All lookups are explicit and deterministic. They do not case-fold, stem, translate, infer synonyms, rank people or use fuzzy matching.

## Editorial corrections

The supplied Material column repeated \`Resources\` and contained the misspelling \`Matterial\`. The implementation retains the first \`Resources\` and replaces the duplicate / typo with \`Feedstock\` and \`Substrate\` to maintain twenty distinct entries.

The supplied Builder column repeated \`Constructor\`. Its second occurrence is replaced with \`Solution Architect\`; the first occurrence and the remaining ordering are retained.

The collections are curated alternatives and related terms, not guarantees of strict dictionary synonymy. For example, \`Plutocrat\`, \`Eulogy\`, \`Algorithm\` and \`Duration\` have narrower or adjacent meanings in their respective domains. Consumers must treat the relation metadata as editorial categorization, not a linguistic proof.

## Reaper usage

\`\`\`rpr
import "../domains/semantic_vocabulary.rpr" as vocabulary

make quality := vocabulary["vocabulary_terms"]("best")
make first_quality_term := vocabulary["vocabulary_term"]("best", 1)
make code_matches := vocabulary["vocabulary_find_exact"]("Codebase")

emit first_quality_term
emit vocabulary["vocabulary_catalog_report"]()
\`\`\`

## Verification

Run from the repository root:

\`\`\`sh
python -m reaper --check examples/semantic_vocabulary.rpr
python -m reaper examples/semantic_vocabulary.rpr
python -m reaper --engine vm examples/semantic_vocabulary.rpr
\`\`\`

Both execution paths must emit \`REAPER_SEMANTIC_VOCABULARY_V1:PASS\`. The fixture checks all eight full arrays, exact spelling and order, one-based lookup, case-sensitive matching, duplicate rejection, invalid input and the 8 / 160 catalog totals.

## Compatibility boundary

The existing five-profile \`domains/semantic_lexicons.rpr\` and its VentuSample audio-label projection remain unchanged. This new vocabulary module is a separate general-purpose terminology catalog; it does not change music genre numerics, audio rendering, compiler tokens, code generation or UI runtime behavior.
