# ASCII-First Source Policy v1

**Applies to:** Reaper, GodRa, Kaskad source surfaces, Pytyliki DSLs, Ventu, DAK source profiles and all first-party custom language grammars.

## Normative source rule

Any source text that a person is expected to type must be possible to enter using an ordinary ASCII keyboard, including a phone keyboard. Canonical source syntax therefore uses:

- English lower-case ASCII keywords.
- Identifiers matching [A-Za-z_][A-Za-z0-9_]*.
- Ordinary ASCII punctuation and operators only.
- One spelling for each keyword, operator and declaration form.
- Named function calls for concepts that would otherwise require special mathematical glyphs.

Do not require Greek letters, Cyrillic identifiers, combining marks, Unicode arrows, mathematical operator glyphs, emoji, decorative sigils or long ornamental punctuation sequences.

## Where UTF-8 remains valid

UTF-8 remains valid in quoted string values, comments, user-visible text, documentation, localization resources, citations and rendered mathematical notation. This policy does not change standard language grammars such as C, C++, Python or Rust; it governs first-party custom DSLs and language surfaces.

## Preferred source forms

| Avoid as required source | Use instead |
|---|---|
| lambda glyph | lambda |
| pi glyph | pi |
| sum glyph | sum(values) |
| mathematical map arrow | x -> f(x) |
| circle composition symbol | compose(A, B) |
| tensor product symbol | tensor_product(A, B) |
| direct sum symbol | direct_sum(A, B) |
| turnstile marker | check P |
| section sigil | section module.name |

## Compatibility

A source-language change is incomplete until the parser, lexer, self-hosted frontend, formatter, IDE syntax highlighter, diagnostics, conformance fixtures, examples, interoperability contracts and documentation agree. Retired spellings may be documented as legacy, but must not remain required to author new source.
